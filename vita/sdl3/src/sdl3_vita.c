/*
 * SDL3 subset for the PS Vita (gta2-vita). Implements the names declared in vita/sdl3/include/SDL3/SDL.h.
 *
 * Real on the Vita: time, delay, atomics, strings, properties, paths and directories (sceIo), threads (pthread),
 * one fixed 960x544 "window", the surface and IO helpers.
 * Stubs for phase 1 (they report failure through SDL_GetError, which the port already handles by falling back):
 * PNG/BMP/WAV decoding, shared objects (mods), gamepads, keyboard and mouse input, text input, clipboard.
 * Input comes in phase 3 through sceCtrl; audio through sceAudioOut; rendering through vitaGL.
 *
 * Licence: MIT (this file), see CREDITS.md.
 */
#include <SDL3/SDL.h>

#include <errno.h>
#include <stdarg.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <psp2/io/dirent.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/rtc.h>

/* ---- errors ---- */

static __thread char g_err[256];

static bool fail(const char *msg)
{
    snprintf(g_err, sizeof g_err, "%s", msg);
    return false;
}

const char *SDL_GetError(void)
{
    return g_err;
}

bool SDL_WasInit(Uint32 flags)
{
    /* the one subsystem the port asks about is VIDEO; the Vita's screen is always there */
    return (flags & SDL_INIT_VIDEO) != 0;
}

void SDL_free(void *mem)
{
    free(mem);
}

/* ---- time ---- */

static Uint64 now_us(void)
{
    return (Uint64)sceKernelGetProcessTimeWide();
}

Uint64 SDL_GetTicks(void)
{
    return now_us() / 1000u;
}

Uint64 SDL_GetTicksNS(void)
{
    return now_us() * 1000u;
}

void SDL_Delay(Uint32 ms)
{
    sceKernelDelayThread((SceUInt)ms * 1000u);
}

/* Unix seconds -> broken-down time. Vita RTC is in ticks since 0001-01-01; SDL_Time is Unix nanoseconds in SDL3,
 * here it is Unix seconds, which is what the port's file-time code passes around. */
bool SDL_TimeToDateTime(SDL_Time ticks, SDL_DateTime *dt, bool localtime)
{
    if (!dt)
        return false;
    time_t t = (time_t)ticks;
    struct tm tm;
    if (localtime ? !localtime_r(&t, &tm) : !gmtime_r(&t, &tm))
        return false;
    dt->year = tm.tm_year + 1900;
    dt->month = tm.tm_mon + 1;
    dt->day = tm.tm_mday;
    dt->hour = tm.tm_hour;
    dt->minute = tm.tm_min;
    dt->second = tm.tm_sec;
    dt->nanosecond = 0;
    dt->day_of_week = tm.tm_wday;
    dt->utc_offset = 0;
    return true;
}

/* ---- strings ---- */

size_t SDL_strlcpy(char *dst, const char *src, size_t maxlen)
{
    size_t n = strlen(src);
    if (maxlen) {
        size_t c = n < maxlen - 1 ? n : maxlen - 1;
        memcpy(dst, src, c);
        dst[c] = '\0';
    }
    return n;
}

size_t SDL_strlcat(char *dst, const char *src, size_t maxlen)
{
    size_t d = strnlen(dst, maxlen);
    if (d == maxlen)
        return maxlen + strlen(src);
    return d + SDL_strlcpy(dst + d, src, maxlen - d);
}

int SDL_strcasecmp(const char *a, const char *b)
{
    for (;; a++, b++) {
        int ca = SDL_tolower((unsigned char)*a), cb = SDL_tolower((unsigned char)*b);
        if (ca != cb)
            return ca - cb;
        if (!ca)
            return 0;
    }
}

int SDL_strncasecmp(const char *a, const char *b, size_t n)
{
    for (size_t i = 0; i < n; i++, a++, b++) {
        int ca = SDL_tolower((unsigned char)*a), cb = SDL_tolower((unsigned char)*b);
        if (ca != cb)
            return ca - cb;
        if (!ca)
            return 0;
    }
    return 0;
}

int SDL_toupper(int c)
{
    return (c >= 'a' && c <= 'z') ? c - 32 : c;
}

int SDL_tolower(int c)
{
    return (c >= 'A' && c <= 'Z') ? c + 32 : c;
}

int SDL_isalpha(int c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

int SDL_isalnum(int c)
{
    return SDL_isalpha(c) || (c >= '0' && c <= '9');
}

int SDL_setenv_unsafe(const char *name, const char *value, int overwrite)
{
    if (!value)
        return unsetenv(name);
    return setenv(name, value, overwrite);
}

/* ---- atomics (single writer or lock-free counters; the port uses them for flags and queues) ---- */

int SDL_GetAtomicInt(SDL_AtomicInt *a)
{
    return __atomic_load_n(&a->value, __ATOMIC_SEQ_CST);
}

int SDL_SetAtomicInt(SDL_AtomicInt *a, int v)
{
    int old = __atomic_exchange_n(&a->value, v, __ATOMIC_SEQ_CST);
    return old;
}

/* ---- properties: a small string -> value table, enough for the port's few uses ---- */

#define PROPS_MAX 16
typedef struct {
    bool used;
    char name[64];
    Sint64 num;
    void *ptr;
} Prop;
typedef struct {
    bool used;
    Prop p[PROPS_MAX];
} PropSet;

static PropSet g_props[8];
static pthread_mutex_t g_props_mu = PTHREAD_MUTEX_INITIALIZER;

static Prop *prop_find(PropSet *s, const char *name, bool create)
{
    for (int i = 0; i < PROPS_MAX; i++)
        if (s->p[i].used && strcmp(s->p[i].name, name) == 0)
            return &s->p[i];
    if (!create)
        return NULL;
    for (int i = 0; i < PROPS_MAX; i++)
        if (!s->p[i].used) {
            s->p[i].used = true;
            SDL_strlcpy(s->p[i].name, name, sizeof s->p[i].name);
            s->p[i].num = 0;
            s->p[i].ptr = NULL;
            return &s->p[i];
        }
    return NULL;
}

SDL_PropertiesID SDL_CreateProperties(void)
{
    pthread_mutex_lock(&g_props_mu);
    SDL_PropertiesID id = 0;
    for (int i = 0; i < 8; i++)
        if (!g_props[i].used) {
            g_props[i].used = true;
            id = (SDL_PropertiesID)(i + 1);
            break;
        }
    pthread_mutex_unlock(&g_props_mu);
    return id;
}

void SDL_DestroyProperties(SDL_PropertiesID props)
{
    if (props < 1 || props > 8)
        return;
    pthread_mutex_lock(&g_props_mu);
    memset(&g_props[props - 1], 0, sizeof g_props[0]);
    pthread_mutex_unlock(&g_props_mu);
}

static PropSet *prop_set(SDL_PropertiesID props)
{
    return (props < 1 || props > 8) ? NULL : &g_props[props - 1];
}

bool SDL_SetNumberProperty(SDL_PropertiesID props, const char *name, Sint64 value)
{
    pthread_mutex_lock(&g_props_mu);
    PropSet *s = prop_set(props);
    Prop *p = s ? prop_find(s, name, true) : NULL;
    if (p)
        p->num = value;
    pthread_mutex_unlock(&g_props_mu);
    return p != NULL;
}

bool SDL_SetBooleanProperty(SDL_PropertiesID props, const char *name, bool value)
{
    return SDL_SetNumberProperty(props, name, value ? 1 : 0);
}

Sint64 SDL_GetNumberProperty(SDL_PropertiesID props, const char *name, Sint64 def)
{
    pthread_mutex_lock(&g_props_mu);
    PropSet *s = prop_set(props);
    Prop *p = s ? prop_find(s, name, false) : NULL;
    Sint64 v = p ? p->num : def;
    pthread_mutex_unlock(&g_props_mu);
    return v;
}

void *SDL_GetPointerProperty(SDL_PropertiesID props, const char *name, void *def)
{
    (void)props;
    (void)name;
    return def;
}

/* ---- paths and directories (Vita: the game's data lives under ux0:data/GTA2VITA/) ---- */

#define DATA_DIR "ux0:data/GTA2VITA/"

/* UTC broken-down time -> Unix seconds (days_from_civil; newlib on the Vita has no timegm) */
static time_t utc_to_unix(int year, int mon, int day, int hour, int min, int sec)
{
    long long y = year;
    if (mon <= 2)
        y -= 1;
    long long era = (y >= 0 ? y : y - 399) / 400;
    long long yoe = y - era * 400;
    long long doy = (153 * (mon > 2 ? mon - 3 : mon + 9) + 2) / 5 + day - 1;
    long long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    long long days = era * 146097 + doe - 719468;
    return (time_t)(days * 86400 + hour * 3600 + min * 60 + sec);
}

bool SDL_GetPathInfo(const char *path, SDL_PathInfo *info)
{
    SceIoStat st;
    if (!path || !info || sceIoGetstat(path, &st) < 0)
        return fail("no such path");
    memset(info, 0, sizeof *info);
    if (SCE_S_ISDIR(st.st_mode))
        info->type = SDL_PATHTYPE_DIRECTORY;
    else if (SCE_S_ISREG(st.st_mode))
        info->type = SDL_PATHTYPE_FILE;
    else
        info->type = SDL_PATHTYPE_OTHER;
    info->size = (Uint64)st.st_size;

    /* SceDateTime -> Unix seconds, UTC */
    info->modify_time = (SDL_Time)utc_to_unix(st.st_mtime.year, st.st_mtime.month, st.st_mtime.day,
                                              st.st_mtime.hour, st.st_mtime.minute, st.st_mtime.second);
    info->create_time = info->modify_time;
    info->access_time = info->modify_time;
    return true;
}

bool SDL_RenamePath(const char *oldpath, const char *newpath)
{
    return sceIoRename(oldpath, newpath) >= 0 ? true : fail("rename failed");
}

bool SDL_CopyFile(const char *oldpath, const char *newpath)
{
    SceUID in = sceIoOpen(oldpath, SCE_O_RDONLY, 0);
    if (in < 0)
        return fail("cannot open the source file");
    SceUID out = sceIoOpen(newpath, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
    if (out < 0) {
        sceIoClose(in);
        return fail("cannot create the destination file");
    }
    static char buf[64 * 1024];
    bool ok = true;
    for (;;) {
        int n = sceIoRead(in, buf, sizeof buf);
        if (n < 0) {
            ok = fail("read failed");
            break;
        }
        if (n == 0)
            break;
        if (sceIoWrite(out, buf, (SceSize)n) != n) {
            ok = fail("write failed");
            break;
        }
    }
    sceIoClose(in);
    sceIoClose(out);
    return ok;
}

bool SDL_CreateDirectory(const char *path)
{
    if (sceIoMkdir(path, 0777) >= 0)
        return true;
    SceIoStat st;
    return sceIoGetstat(path, &st) >= 0 && SCE_S_ISDIR(st.st_mode);
}

const char *SDL_GetBasePath(void)
{
    return DATA_DIR;
}

const char *SDL_GetAndroidExternalStoragePath(void)
{
    return NULL;
}

bool SDL_EnumerateDirectory(const char *path, SDL_EnumerateDirectoryCallback callback, void *userdata)
{
    SceUID dir = sceIoDopen(path);
    if (dir < 0)
        return fail("cannot open the directory");
    SceIoDirent de;
    bool ok = true;
    while (sceIoDread(dir, &de) > 0) {
        if (strcmp(de.d_name, ".") == 0 || strcmp(de.d_name, "..") == 0)
            continue;
        SDL_EnumerationResult r = callback(userdata, path, de.d_name);
        if (r == SDL_ENUM_SUCCESS)
            break;
        if (r == SDL_ENUM_FAILURE) {
            ok = fail("enumeration stopped by the callback");
            break;
        }
    }
    sceIoDclose(dir);
    return ok;
}

/* Glob with one '*' wildcard (the port uses "*.mmp"). */
static bool glob_match(const char *pat, const char *name, bool nocase)
{
    const char *star = strchr(pat, '*');
    if (!star)
        return nocase ? SDL_strcasecmp(pat, name) == 0 : strcmp(pat, name) == 0;
    size_t pre = (size_t)(star - pat), suf = strlen(star + 1), n = strlen(name);
    if (n < pre + suf)
        return false;
    const char *tail = name + n - suf;
    if (nocase)
        return SDL_strncasecmp(pat, name, pre) == 0 && SDL_strcasecmp(star + 1, tail) == 0;
    return strncmp(pat, name, pre) == 0 && strcmp(star + 1, tail) == 0;
}

typedef struct {
    char **list;
    int n, cap;
    const char *pat;
    bool nocase;
} GlobAcc;

static SDL_EnumerationResult glob_one(void *ud, const char *dirname, const char *fname)
{
    (void)dirname;
    GlobAcc *g = ud;
    if (!glob_match(g->pat, fname, g->nocase))
        return SDL_ENUM_CONTINUE;
    if (g->n == g->cap) {
        int nc = g->cap ? g->cap * 2 : 16;
        char **nl = realloc(g->list, (size_t)nc * sizeof *nl);
        if (!nl)
            return SDL_ENUM_FAILURE;
        g->list = nl;
        g->cap = nc;
    }
    g->list[g->n] = strdup(fname);
    if (!g->list[g->n])
        return SDL_ENUM_FAILURE;
    g->n++;
    return SDL_ENUM_CONTINUE;
}

char **SDL_GlobDirectory(const char *path, const char *pattern, Uint32 flags, int *count)
{
    GlobAcc g = {NULL, 0, 0, pattern ? pattern : "*", (flags & SDL_GLOB_CASEINSENSITIVE) != 0};
    if (count)
        *count = 0;
    if (!SDL_EnumerateDirectory(path, glob_one, &g) && g.n == 0) {
        free(g.list);
        return NULL;
    }
    if (count)
        *count = g.n;
    /* NULL-terminated, as SDL does */
    char **out = realloc(g.list, (size_t)(g.n + 1) * sizeof *out);
    if (!out) {
        free(g.list);
        return NULL;
    }
    out[g.n] = NULL;
    return out;
}

/* ---- IO streams, images and audio files ---- */

struct SDL_IOStream {
    const Uint8 *mem;   /* memory streams */
    size_t size;
    size_t pos;
    FILE *fp;           /* file streams */
};

SDL_IOStream *SDL_IOFromConstMem(const void *mem, size_t size)
{
    SDL_IOStream *io = calloc(1, sizeof *io);
    if (!io)
        return NULL;
    io->mem = mem;
    io->size = size;
    return io;
}

SDL_IOStream *SDL_IOFromFile(const char *file, const char *mode)
{
    FILE *fp = fopen(file, mode);
    if (!fp) {
        fail("cannot open the file");
        return NULL;
    }
    SDL_IOStream *io = calloc(1, sizeof *io);
    if (!io) {
        fclose(fp);
        return NULL;
    }
    io->fp = fp;
    return io;
}

bool SDL_CloseIO(SDL_IOStream *ctx)
{
    if (!ctx)
        return false;
    bool ok = !ctx->fp || fclose(ctx->fp) == 0;
    free(ctx);
    return ok;
}

Sint64 SDL_GetIOSize(SDL_IOStream *ctx)
{
    if (!ctx)
        return -1;
    if (ctx->fp) {
        long cur = ftell(ctx->fp);
        fseek(ctx->fp, 0, SEEK_END);
        long end = ftell(ctx->fp);
        fseek(ctx->fp, cur, SEEK_SET);
        return end;
    }
    return (Sint64)ctx->size;
}

size_t SDL_ReadIO(SDL_IOStream *ctx, void *ptr, size_t size)
{
    if (!ctx)
        return 0;
    if (ctx->fp)
        return fread(ptr, 1, size, ctx->fp);
    size_t left = ctx->pos < ctx->size ? ctx->size - ctx->pos : 0;
    size_t n = size < left ? size : left;
    memcpy(ptr, ctx->mem + ctx->pos, n);
    ctx->pos += n;
    return n;
}

size_t SDL_WriteIO(SDL_IOStream *ctx, const void *ptr, size_t size)
{
    if (!ctx || !ctx->fp)
        return 0;   /* memory streams are read-only */
    return fwrite(ptr, 1, size, ctx->fp);
}

Sint64 SDL_SeekIO(SDL_IOStream *ctx, Sint64 offset, SDL_IOWhence whence)
{
    if (!ctx)
        return -1;
    if (ctx->fp) {
        int w = whence == SDL_IO_SEEK_SET ? SEEK_SET : whence == SDL_IO_SEEK_CUR ? SEEK_CUR : SEEK_END;
        if (fseek(ctx->fp, (long)offset, w) != 0)
            return -1;
        return ftell(ctx->fp);
    }
    Sint64 base = whence == SDL_IO_SEEK_SET ? 0 : whence == SDL_IO_SEEK_CUR ? (Sint64)ctx->pos : (Sint64)ctx->size;
    Sint64 np = base + offset;
    if (np < 0 || np > (Sint64)ctx->size)
        return -1;
    ctx->pos = (size_t)np;
    return np;
}

size_t SDL_IOprintf(SDL_IOStream *ctx, const char *fmt, ...)
{
    if (!ctx || !ctx->fp)
        return 0;
    va_list ap;
    va_start(ap, fmt);
    int n = vfprintf(ctx->fp, fmt, ap);
    va_end(ap);
    return n < 0 ? 0 : (size_t)n;
}

void *SDL_LoadFile(const char *file, size_t *datasize)
{
    FILE *fp = fopen(file, "rb");
    if (!fp) {
        fail("cannot open the file");
        return NULL;
    }
    fseek(fp, 0, SEEK_END);
    long n = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    void *buf = n > 0 ? malloc((size_t)n) : NULL;
    size_t got = buf ? fread(buf, 1, (size_t)n, fp) : 0;
    fclose(fp);
    if (!buf) {
        fail("out of memory");
        return NULL;
    }
    if (datasize)
        *datasize = got;
    return buf;
}

bool SDL_RemovePath(const char *path)
{
    return remove(path) == 0 ? true : fail("cannot remove the path");
}

bool SDL_ShowSimpleMessageBox(Uint32 flags, const char *title, const char *message, SDL_Window *window)
{
    (void)flags;
    (void)window;
    fprintf(stderr, "%s: %s\n", title ? title : "", message ? message : "");
    return true;
}

SDL_Surface *SDL_LoadPNG(const char *file)
{
    (void)file;
    fail("PNG decoding is not in the phase-1 Vita build");
    return NULL;
}

SDL_Surface *SDL_LoadPNG_IO(SDL_IOStream *src, bool closeio)
{
    if (closeio)
        free(src);
    fail("PNG decoding is not in the phase-1 Vita build");
    return NULL;
}

SDL_Surface *SDL_LoadBMP(const char *file)
{
    (void)file;
    fail("BMP decoding is not in the phase-1 Vita build");
    return NULL;
}

/* The port converts decoded pictures to RGBA32 and frees them; with no decoder there are none to convert. */
SDL_Surface *SDL_ConvertSurface(SDL_Surface *src, SDL_PixelFormat fmt)
{
    (void)src;
    (void)fmt;
    fail("no surfaces without a decoder");
    return NULL;
}

void SDL_DestroySurface(SDL_Surface *surface)
{
    if (!surface)
        return;
    free(surface->pixels);
    free(surface);
}

bool SDL_LoadWAV_IO(SDL_IOStream *src, bool closeio, SDL_AudioSpec *spec, Uint8 **audio_buf, Uint32 *audio_len)
{
    (void)spec;
    (void)audio_buf;
    (void)audio_len;
    if (closeio)
        free(src);
    return fail("WAV decoding is not in the phase-1 Vita build");
}

/* ---- shared objects: mods are dlopen'd on desktop; the Vita build has no mods ---- */

SDL_SharedObject *SDL_LoadObject(const char *sofile)
{
    (void)sofile;
    fail("mods are not available on the Vita");
    return NULL;
}

SDL_FunctionPointer SDL_LoadFunction(SDL_SharedObject *handle, const char *name)
{
    (void)handle;
    (void)name;
    return NULL;
}

/* ---- threads ---- */

struct SDL_Thread {
    pthread_t th;
    SDL_ThreadFunction fn;
    void *data;
};

static void *thread_entry(void *arg)
{
    SDL_Thread *t = arg;
    t->fn(t->data);
    return NULL;
}

SDL_Thread *SDL_CreateThread(SDL_ThreadFunction fn, const char *name, void *data)
{
    (void)name;
    SDL_Thread *t = calloc(1, sizeof *t);
    if (!t)
        return NULL;
    t->fn = fn;
    t->data = data;
    if (pthread_create(&t->th, NULL, thread_entry, t) != 0) {
        free(t);
        fail("cannot create a thread");
        return NULL;
    }
    return t;
}

void SDL_DetachThread(SDL_Thread *thread)
{
    if (!thread)
        return;
    pthread_detach(thread->th);
    /* the thread keeps its SDL_Thread until it returns; it is not freed here (small, once per thread) */
}

/* ---- windows and displays: one fixed 960x544 screen (see config/defaults.ini) ---- */

struct SDL_Window {
    int w, h;
};

static SDL_Window g_window = {960, 544};
static SDL_Window *g_window_list[1] = {&g_window};
static SDL_DisplayMode g_mode = {1, 960, 544, 60.0f};

bool SDL_GetWindowSize(SDL_Window *win, int *w, int *h)
{
    if (!win)
        return false;
    if (w)
        *w = win->w;
    if (h)
        *h = win->h;
    return true;
}

bool SDL_GetWindowSizeInPixels(SDL_Window *win, int *w, int *h)
{
    return SDL_GetWindowSize(win, w, h);
}

bool SDL_SetWindowFullscreen(SDL_Window *win, bool fullscreen)
{
    (void)fullscreen; /* the Vita has no windowed mode: always fullscreen */
    return win != NULL;
}

bool SDL_SetWindowFullscreenMode(SDL_Window *win, const SDL_DisplayMode *mode)
{
    (void)mode;
    return win != NULL;
}

bool SDL_SetWindowSize(SDL_Window *win, int w, int h)
{
    (void)w;
    (void)h;
    return win != NULL;
}

bool SDL_SetWindowPosition(SDL_Window *win, int x, int y)
{
    (void)x;
    (void)y;
    return win != NULL;
}

bool SDL_ShowWindow(SDL_Window *win)
{
    return win != NULL;
}

bool SDL_SyncWindow(SDL_Window *win)
{
    return win != NULL;
}

SDL_PropertiesID SDL_GetWindowProperties(SDL_Window *win)
{
    (void)win;
    return 0;
}

SDL_Window *SDL_GetKeyboardFocus(void)
{
    return &g_window;
}

SDL_Window **SDL_GetWindows(int *count)
{
    if (count)
        *count = 1;
    return g_window_list;
}

SDL_DisplayID SDL_GetDisplayForWindow(SDL_Window *win)
{
    return win ? g_mode.displayID : 0;
}

const SDL_DisplayMode *SDL_GetCurrentDisplayMode(SDL_DisplayID displayID)
{
    return displayID ? &g_mode : NULL;
}

const SDL_DisplayMode *SDL_GetDesktopDisplayMode(SDL_DisplayID displayID)
{
    return displayID ? &g_mode : NULL;
}

/* ---- text input, clipboard: no keyboard or clipboard on the Vita (phase 1) ---- */

bool SDL_StartTextInputWithProperties(SDL_Window *win, SDL_PropertiesID props)
{
    (void)props;
    return win != NULL;
}

bool SDL_StopTextInput(SDL_Window *win)
{
    return win != NULL;
}

bool SDL_HasClipboardText(void)
{
    return false;
}

char *SDL_GetClipboardText(void)
{
    return NULL;
}

/* ---- events, keyboard, mouse, gamepads: phase 1 reports nothing; phase 3 maps sceCtrl here ---- */

bool SDL_AddEventWatch(SDL_EventFilter filter, void *userdata)
{
    (void)filter;
    (void)userdata;
    return true; /* no events are generated yet, so the filter is never called */
}

const bool *SDL_GetKeyboardState(int *numkeys)
{
    static bool none[512];
    if (numkeys)
        *numkeys = 512;
    return none;
}

SDL_MouseButtonFlags SDL_GetMouseState(float *x, float *y)
{
    if (x)
        *x = 0.0f;
    if (y)
        *y = 0.0f;
    return 0;
}

SDL_JoystickID *SDL_GetGamepads(int *count)
{
    if (count)
        *count = 0;
    return NULL;
}

SDL_Gamepad *SDL_GetGamepadFromID(SDL_JoystickID instance_id)
{
    (void)instance_id;
    return NULL;
}

Sint16 SDL_GetGamepadAxis(SDL_Gamepad *gamepad, SDL_GamepadAxis axis)
{
    (void)gamepad;
    (void)axis;
    return 0;
}

SDL_GamepadType SDL_GetGamepadTypeForID(SDL_JoystickID instance_id)
{
    (void)instance_id;
    return SDL_GAMEPAD_TYPE_UNKNOWN;
}

/* ===== runtime-subset names (see SDL.h) ===== */

int SDL_GetVersion(void)
{
    return 3 * 1000000 + 2 * 1000 + 0;   /* 3.2.0, see SDL_VERSIONNUM_* */
}

const char *SDL_GetPlatform(void)
{
    return "PlayStation Vita";
}

int SDL_GetSystemRAM(void)
{
    return 512;   /* MB */
}

int SDL_GetNumLogicalCPUCores(void)
{
    return 2;
}

bool SDL_Init(Uint32 flags)
{
    (void)flags;
    return true;
}

bool SDL_InitSubSystem(Uint32 flags)
{
    (void)flags;
    return true;
}

void SDL_Quit(void)
{
}

bool SDL_SetHint(const char *name, const char *value)
{
    (void)name;
    (void)value;
    return true;
}

bool SDL_GetBooleanProperty(SDL_PropertiesID props, const char *name, bool def)
{
    pthread_mutex_lock(&g_props_mu);
    PropSet *s = prop_set(props);
    Prop *p = s ? prop_find(s, name, false) : NULL;
    bool v = p ? p->num != 0 : def;
    pthread_mutex_unlock(&g_props_mu);
    return v;
}

bool SDL_CompareAndSwapAtomicInt(SDL_AtomicInt *a, int oldval, int newval)
{
    return __atomic_compare_exchange_n(&a->value, &oldval, newval, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
}

bool SDL_SetCurrentThreadPriority(SDL_ThreadPriority priority)
{
    (void)priority;   /* the Vita schedules its own threads; priorities are not changed */
    return true;
}

char *SDL_strdup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *d = malloc(n);
    if (d)
        memcpy(d, s, n);
    return d;
}

size_t SDL_strlen(const char *s)
{
    return strlen(s);
}

int SDL_snprintf(char *dst, size_t maxlen, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(dst, maxlen, fmt, ap);
    va_end(ap);
    return n;
}

char *SDL_strtok_r(char *s, const char *delim, char **saveptr)
{
    char *p = s ? s : *saveptr;
    if (!p)
        return NULL;
    p += strspn(p, delim);
    if (!*p) {
        *saveptr = p;
        return NULL;
    }
    char *end = p + strcspn(p, delim);
    if (*end) {
        *end = '\0';
        *saveptr = end + 1;
    } else {
        *saveptr = end;
    }
    return p;
}

/* windows, cursor, displays: one fixed screen */

SDL_Window *SDL_CreateWindow(const char *title, int w, int h, Uint32 flags)
{
    (void)title;
    (void)w;
    (void)h;
    (void)flags;
    return &g_window;
}

void SDL_DestroyWindow(SDL_Window *win)
{
    (void)win;
}

bool SDL_HideWindow(SDL_Window *win)
{
    return win != NULL;
}

bool SDL_RaiseWindow(SDL_Window *win)
{
    return win != NULL;
}

bool SDL_SetWindowTitle(SDL_Window *win, const char *title)
{
    (void)title;
    return win != NULL;
}

bool SDL_ShowCursor(void)
{
    return true;
}

bool SDL_HideCursor(void)
{
    return true;
}

SDL_DisplayID SDL_GetPrimaryDisplay(void)
{
    return g_mode.displayID;
}

/* events: none yet */

bool SDL_PollEvent(SDL_Event *event)
{
    (void)event;
    return false;
}

void SDL_PumpEvents(void)
{
}

/* keyboard names: no keyboard on the Vita (phase 1) */

SDL_Keycode SDL_GetKeyFromScancode(SDL_Scancode scancode, SDL_Keymod modstate, bool key_event)
{
    (void)modstate;
    (void)key_event;
    return (SDL_Keycode)scancode;
}

const char *SDL_GetScancodeName(SDL_Scancode scancode)
{
    (void)scancode;
    return "";
}

SDL_Scancode SDL_GetScancodeFromName(const char *name)
{
    (void)name;
    return SDL_SCANCODE_UNKNOWN;
}

/* gamepads and haptics: none yet (phase 3 maps sceCtrl) */

SDL_Gamepad *SDL_OpenGamepad(SDL_JoystickID instance_id)
{
    (void)instance_id;
    return NULL;
}

void SDL_CloseGamepad(SDL_Gamepad *gamepad)
{
    (void)gamepad;
}

Uint8 SDL_GetGamepadButton(SDL_Gamepad *gamepad, SDL_GamepadButton button)
{
    (void)gamepad;
    (void)button;
    return 0;
}

SDL_JoystickID SDL_GetGamepadID(SDL_Gamepad *gamepad)
{
    (void)gamepad;
    return 0;
}

const char *SDL_GetGamepadName(SDL_Gamepad *gamepad)
{
    (void)gamepad;
    return "PS Vita";
}

SDL_PropertiesID SDL_GetGamepadProperties(SDL_Gamepad *gamepad)
{
    (void)gamepad;
    return 0;
}

int SDL_GetGamepadConnectionState(SDL_Gamepad *gamepad)
{
    (void)gamepad;
    return 0;
}

bool SDL_RumbleGamepad(SDL_Gamepad *gamepad, Uint16 low, Uint16 high, Uint32 duration_ms)
{
    (void)gamepad;
    (void)low;
    (void)high;
    (void)duration_ms;
    return false;
}

SDL_HapticID *SDL_GetHaptics(int *count)
{
    if (count)
        *count = 0;
    return NULL;
}

const char *SDL_GetHapticNameForID(SDL_HapticID instance_id)
{
    (void)instance_id;
    return NULL;
}

SDL_Haptic *SDL_OpenHaptic(SDL_HapticID instance_id)
{
    (void)instance_id;
    return NULL;
}

void SDL_CloseHaptic(SDL_Haptic *haptic)
{
    (void)haptic;
}

bool SDL_InitHapticRumble(SDL_Haptic *haptic)
{
    (void)haptic;
    return false;
}

bool SDL_PlayHapticRumble(SDL_Haptic *haptic, float strength, Uint32 length)
{
    (void)haptic;
    (void)strength;
    (void)length;
    return false;
}

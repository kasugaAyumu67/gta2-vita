/*
 * Minimal SDL3 API for the PS Vita build (gta2-vita).
 *
 * SDL3 does not run on the Vita, so the port (port/src) and the parts of the winrecomp runtime it needs are built
 * against this header instead. It declares ONLY the names the port uses (132 identifiers, see docs/PLAN.md) with the
 * same names, types and SDL3 values, so the port's source is unchanged. Implementations live in
 * vita/sdl3/src/sdl3_vita.c and are backed by sceCtrl, sceAudioOut, sceIo and pthreads.
 *
 * Constants with SDL3's values: SDL_SCANCODE_* (USB HID usage), SDL_EVENT_*, SDL_PIXELFORMAT_*, SDL_WINDOWPOS_*,
 * SDL_GAMEPAD_*, SDL_PATHTYPE_*. Licence: MIT (this file), see CREDITS.md. Not a copy of SDL; SDL is zlib.
 */
#ifndef GTA2_VITA_SDL3_SDL_H
#define GTA2_VITA_SDL3_SDL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SDLCALL
#define SDL_min(a, b)  (((a) < (b)) ? (a) : (b))
#define SDL_max(a, b)  (((a) > (b)) ? (a) : (b))
#define SDL_clamp(x, lo, hi) (((x) < (lo)) ? (lo) : (((x) > (hi)) ? (hi) : (x)))

typedef uint8_t  Uint8;
typedef uint16_t Uint16;
typedef int16_t  Sint16;
typedef uint32_t Uint32;
typedef int32_t  Sint32;
typedef uint64_t Uint64;
typedef int64_t  Sint64;

/* ---- init / errors / time ---- */
#define SDL_INIT_VIDEO 0x00000020u
bool SDL_WasInit(Uint32 flags);
const char *SDL_GetError(void);
void SDL_free(void *mem);
Uint64 SDL_GetTicks(void);
Uint64 SDL_GetTicksNS(void);
void SDL_Delay(Uint32 ms);

typedef Sint64 SDL_Time;
typedef struct SDL_DateTime {
    int year, month, day, hour, minute, second;
    int nanosecond, day_of_week, utc_offset;
} SDL_DateTime;
bool SDL_TimeToDateTime(SDL_Time ticks, SDL_DateTime *dt, bool localtime);

/* ---- strings / ctype ---- */
size_t SDL_strlcpy(char *dst, const char *src, size_t maxlen);
size_t SDL_strlcat(char *dst, const char *src, size_t maxlen);
int SDL_strcasecmp(const char *a, const char *b);
int SDL_strncasecmp(const char *a, const char *b, size_t n);
int SDL_toupper(int c);
int SDL_tolower(int c);
int SDL_isalpha(int c);
int SDL_isalnum(int c);
int SDL_setenv_unsafe(const char *name, const char *value, int overwrite);

/* ---- atomics ---- */
typedef struct SDL_AtomicInt { int value; } SDL_AtomicInt;
int SDL_GetAtomicInt(SDL_AtomicInt *a);
int SDL_SetAtomicInt(SDL_AtomicInt *a, int v);

/* ---- properties ---- */
typedef Uint32 SDL_PropertiesID;
#define SDL_PROP_TEXTINPUT_ANDROID_INPUTTYPE_NUMBER "SDL.textinput.android.inputtype"
#define SDL_PROP_TEXTINPUT_AUTOCORRECT_BOOLEAN      "SDL.textinput.autocorrect"
#define SDL_PROP_WINDOW_WIN32_HWND_POINTER          "SDL.window.win32.hwnd"
#define SDL_PROP_WINDOW_X11_WINDOW_NUMBER           "SDL.window.x11.window"
SDL_PropertiesID SDL_CreateProperties(void);
void SDL_DestroyProperties(SDL_PropertiesID props);
bool SDL_SetNumberProperty(SDL_PropertiesID props, const char *name, Sint64 value);
bool SDL_SetBooleanProperty(SDL_PropertiesID props, const char *name, bool value);
Sint64 SDL_GetNumberProperty(SDL_PropertiesID props, const char *name, Sint64 def);
void *SDL_GetPointerProperty(SDL_PropertiesID props, const char *name, void *def);

/* ---- files, paths, directories ---- */
typedef enum SDL_PathType {
    SDL_PATHTYPE_NONE,
    SDL_PATHTYPE_FILE,
    SDL_PATHTYPE_DIRECTORY,
    SDL_PATHTYPE_OTHER
} SDL_PathType;
typedef struct SDL_PathInfo {
    SDL_PathType type;
    Uint64 size;
    SDL_Time create_time, modify_time, access_time;
} SDL_PathInfo;
bool SDL_GetPathInfo(const char *path, SDL_PathInfo *info);
bool SDL_RenamePath(const char *oldpath, const char *newpath);
bool SDL_CopyFile(const char *oldpath, const char *newpath);
bool SDL_CreateDirectory(const char *path);
const char *SDL_GetBasePath(void);
const char *SDL_GetAndroidExternalStoragePath(void);

typedef enum SDL_EnumerationResult {
    SDL_ENUM_CONTINUE,
    SDL_ENUM_SUCCESS,
    SDL_ENUM_FAILURE
} SDL_EnumerationResult;
typedef SDL_EnumerationResult (SDLCALL *SDL_EnumerateDirectoryCallback)(void *userdata, const char *dirname, const char *fname);
bool SDL_EnumerateDirectory(const char *path, SDL_EnumerateDirectoryCallback callback, void *userdata);
#define SDL_GLOB_CASEINSENSITIVE 0x1u
char **SDL_GlobDirectory(const char *path, const char *pattern, Uint32 flags, int *count);

/* ---- IO streams, images, audio files ---- */
typedef struct SDL_IOStream SDL_IOStream;
SDL_IOStream *SDL_IOFromConstMem(const void *mem, size_t size);

typedef enum SDL_PixelFormat {
    SDL_PIXELFORMAT_UNKNOWN = 0,
    SDL_PIXELFORMAT_RGBA32 = 0x16462004u   /* SDL3 value, see SDL_pixels.h */
} SDL_PixelFormat;
typedef struct SDL_Surface {
    int w, h;
    int pitch;
    void *pixels;
    SDL_PixelFormat format;
} SDL_Surface;
SDL_Surface *SDL_LoadPNG(const char *file);
SDL_Surface *SDL_LoadPNG_IO(SDL_IOStream *src, bool closeio);
SDL_Surface *SDL_LoadBMP(const char *file);
SDL_Surface *SDL_ConvertSurface(SDL_Surface *src, SDL_PixelFormat fmt);
void SDL_DestroySurface(SDL_Surface *surface);

typedef Uint16 SDL_AudioFormat;
#define SDL_AUDIO_S16LE 0x8010u
typedef struct SDL_AudioSpec {
    SDL_AudioFormat format;
    int channels;
    int freq;
} SDL_AudioSpec;
bool SDL_LoadWAV_IO(SDL_IOStream *src, bool closeio, SDL_AudioSpec *spec, Uint8 **audio_buf, Uint32 *audio_len);

/* ---- shared objects (mods); not available on the Vita: always fail ---- */
typedef struct SDL_SharedObject SDL_SharedObject;
typedef void (*SDL_FunctionPointer)(void);
SDL_SharedObject *SDL_LoadObject(const char *sofile);
SDL_FunctionPointer SDL_LoadFunction(SDL_SharedObject *handle, const char *name);

/* ---- threads ---- */
typedef struct SDL_Thread SDL_Thread;
typedef int (SDLCALL *SDL_ThreadFunction)(void *data);
SDL_Thread *SDL_CreateThread(SDL_ThreadFunction fn, const char *name, void *data);
void SDL_DetachThread(SDL_Thread *thread);

/* ---- windows and displays (the Vita has one 960x544 screen) ---- */
typedef struct SDL_Window SDL_Window;
typedef Uint32 SDL_DisplayID;
typedef struct SDL_DisplayMode {
    SDL_DisplayID displayID;
    int w, h;
    float refresh_rate;
} SDL_DisplayMode;
#define SDL_WINDOWPOS_CENTERED 0x2FFF0000u
bool SDL_GetWindowSize(SDL_Window *win, int *w, int *h);
bool SDL_GetWindowSizeInPixels(SDL_Window *win, int *w, int *h);
bool SDL_SetWindowFullscreen(SDL_Window *win, bool fullscreen);
bool SDL_SetWindowFullscreenMode(SDL_Window *win, const SDL_DisplayMode *mode);
bool SDL_SetWindowSize(SDL_Window *win, int w, int h);
bool SDL_SetWindowPosition(SDL_Window *win, int x, int y);
bool SDL_ShowWindow(SDL_Window *win);
bool SDL_SyncWindow(SDL_Window *win);
SDL_PropertiesID SDL_GetWindowProperties(SDL_Window *win);
SDL_Window *SDL_GetKeyboardFocus(void);
SDL_Window **SDL_GetWindows(int *count);
SDL_DisplayID SDL_GetDisplayForWindow(SDL_Window *win);
const SDL_DisplayMode *SDL_GetCurrentDisplayMode(SDL_DisplayID displayID);
const SDL_DisplayMode *SDL_GetDesktopDisplayMode(SDL_DisplayID displayID);

/* ---- text input and clipboard (no keyboard on the Vita: text input is a no-op) ---- */
bool SDL_StartTextInputWithProperties(SDL_Window *win, SDL_PropertiesID props);
bool SDL_StopTextInput(SDL_Window *win);
bool SDL_HasClipboardText(void);
char *SDL_GetClipboardText(void);

/* ---- events, keyboard, mouse ---- */
typedef Uint32 SDL_EventType;
#define SDL_EVENT_KEY_DOWN 0x300u
typedef struct SDL_KeyboardEvent {
    SDL_EventType type;
    Uint32 reserved;
    Uint64 timestamp;
    SDL_Window *windowID;
    Uint32 which;
    Uint16 scancode_pad;
    Uint16 mod;
    Uint16 raw;
    Uint32 keysym_pad;
    bool down;
    bool repeat;
    Uint32 scancode;
} SDL_KeyboardEvent;
typedef union SDL_Event {
    SDL_EventType type;
    SDL_KeyboardEvent key;
    Uint8 padding[128];
} SDL_Event;
typedef bool (SDLCALL *SDL_EventFilter)(void *userdata, SDL_Event *event);
bool SDL_AddEventWatch(SDL_EventFilter filter, void *userdata);

typedef enum SDL_Scancode {
    SDL_SCANCODE_UNKNOWN = 0,
    SDL_SCANCODE_A = 4, SDL_SCANCODE_B = 5, SDL_SCANCODE_C = 6, SDL_SCANCODE_D = 7, SDL_SCANCODE_E = 8,
    SDL_SCANCODE_F = 9, SDL_SCANCODE_G = 10, SDL_SCANCODE_H = 11, SDL_SCANCODE_I = 12, SDL_SCANCODE_J = 13,
    SDL_SCANCODE_K = 14, SDL_SCANCODE_L = 15, SDL_SCANCODE_M = 16, SDL_SCANCODE_N = 17, SDL_SCANCODE_O = 18,
    SDL_SCANCODE_P = 19, SDL_SCANCODE_Q = 20, SDL_SCANCODE_R = 21, SDL_SCANCODE_S = 22, SDL_SCANCODE_T = 23,
    SDL_SCANCODE_U = 24, SDL_SCANCODE_V = 25, SDL_SCANCODE_W = 26, SDL_SCANCODE_X = 27, SDL_SCANCODE_Y = 28,
    SDL_SCANCODE_Z = 29,
    SDL_SCANCODE_BACKSPACE = 42,
    SDL_SCANCODE_SPACE = 44,
    SDL_SCANCODE_DELETE = 76,
    SDL_SCANCODE_RIGHT = 79,
    SDL_SCANCODE_LEFT = 80,
    SDL_SCANCODE_DOWN = 81,
    SDL_SCANCODE_UP = 82
} SDL_Scancode;
const bool *SDL_GetKeyboardState(int *numkeys);

typedef Uint32 SDL_MouseButtonFlags;
#define SDL_BUTTON_LMASK (1u << 0)
#define SDL_BUTTON_RMASK (1u << 2)
SDL_MouseButtonFlags SDL_GetMouseState(float *x, float *y);

typedef Uint32 SDL_JoystickID;
typedef struct SDL_Gamepad SDL_Gamepad;
typedef enum SDL_GamepadType {
    SDL_GAMEPAD_TYPE_UNKNOWN = 0,
    SDL_GAMEPAD_TYPE_PS3 = 4,
    SDL_GAMEPAD_TYPE_PS4 = 5,
    SDL_GAMEPAD_TYPE_PS5 = 6,
    SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO = 7,
    SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT = 8,
    SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT = 9,
    SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR = 10
} SDL_GamepadType;
typedef enum SDL_GamepadAxis {
    SDL_GAMEPAD_AXIS_INVALID = -1,
    SDL_GAMEPAD_AXIS_LEFTX = 0, SDL_GAMEPAD_AXIS_LEFTY = 1,
    SDL_GAMEPAD_AXIS_RIGHTX = 2, SDL_GAMEPAD_AXIS_RIGHTY = 3,
    SDL_GAMEPAD_AXIS_LEFT_TRIGGER = 4, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER = 5
} SDL_GamepadAxis;
SDL_JoystickID *SDL_GetGamepads(int *count);
SDL_Gamepad *SDL_GetGamepadFromID(SDL_JoystickID instance_id);
Sint16 SDL_GetGamepadAxis(SDL_Gamepad *gamepad, SDL_GamepadAxis axis);
SDL_GamepadType SDL_GetGamepadTypeForID(SDL_JoystickID instance_id);

#ifdef __cplusplus
}
#endif

#endif /* GTA2_VITA_SDL3_SDL_H */

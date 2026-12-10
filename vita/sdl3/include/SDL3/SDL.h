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
typedef Uint32 SDL_JoystickID;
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
typedef struct SDL_MouseWheelEvent {
    SDL_EventType type;
    Uint32 reserved;
    Uint64 timestamp;
    SDL_Window *windowID;
    Uint32 which;
    float x, y;
} SDL_MouseWheelEvent;
typedef struct SDL_GamepadDeviceEvent {
    SDL_EventType type;
    Uint32 reserved;
    Uint64 timestamp;
    SDL_JoystickID which;
} SDL_GamepadDeviceEvent;
typedef union SDL_Event {
    SDL_EventType type;
    SDL_KeyboardEvent key;
    SDL_MouseWheelEvent wheel;
    SDL_GamepadDeviceEvent gdevice;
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

/* ===== added for the runtime subset (winrecomp/runtime) ===== */

#define SDL_INIT_HAPTIC  0x00001000u
#define SDL_INIT_GAMEPAD 0x00002000u
#define SDL_INIT_EVENTS  0x00004000u
#define SDL_WINDOW_HIDDEN    0x00000008u
#define SDL_WINDOW_RESIZABLE 0x00000020u
#define SDL_WINDOW_VULKAN    0x10000000u
#define SDL_HINT_NO_SIGNAL_HANDLERS "SDL_NO_SIGNAL_HANDLERS"
/* SDL3 defines these as functions of a version number (SDL_VERSIONNUM_MAJOR(v) etc.) */
#define SDL_VERSIONNUM_MAJOR(v) ((v) / 1000000)
#define SDL_VERSIONNUM_MINOR(v) (((v) / 1000) % 1000)
#define SDL_VERSIONNUM_MICRO(v) ((v) % 1000)
#define SDL_MESSAGEBOX_ERROR 0x00000010u
#define SDL_JOYSTICK_CONNECTION_WIRELESS 1
#define SDL_PROP_GAMEPAD_CAP_RUMBLE_BOOLEAN "SDL.gamepad.cap.rumble"

int SDL_GetVersion(void);
/* keycodes: ASCII for the plain keys, SDL_SCANCODE_MASK | scancode for the rest (SDL3) */
#define SDLK_SCANCODE_MASK (1u << 30)
#define SDLK_BACKSPACE 0x08u
#define SDLK_TAB       0x09u
#define SDLK_RETURN    0x0Du
#define SDLK_ESCAPE    0x1Bu
#define SDLK_SPACE     0x20u
#define SDLK_KP_ENTER  (SDLK_SCANCODE_MASK | 88u)
const char *SDL_GetPlatform(void);
int SDL_GetSystemRAM(void);
int SDL_GetNumLogicalCPUCores(void);
bool SDL_Init(Uint32 flags);
bool SDL_InitSubSystem(Uint32 flags);
void SDL_Quit(void);
bool SDL_SetHint(const char *name, const char *value);
bool SDL_GetBooleanProperty(SDL_PropertiesID props, const char *name, bool def);
bool SDL_CompareAndSwapAtomicInt(SDL_AtomicInt *a, int oldval, int newval);

typedef enum SDL_ThreadPriority {
    SDL_THREAD_PRIORITY_LOW,
    SDL_THREAD_PRIORITY_NORMAL,
    SDL_THREAD_PRIORITY_HIGH,
    SDL_THREAD_PRIORITY_TIME_CRITICAL
} SDL_ThreadPriority;
bool SDL_SetCurrentThreadPriority(SDL_ThreadPriority priority);

/* string helpers that SDL3 exports */
char *SDL_strdup(const char *s);
size_t SDL_strlen(const char *s);
int SDL_snprintf(char *dst, size_t maxlen, const char *fmt, ...);
char *SDL_strtok_r(char *s, const char *delim, char **saveptr);

/* IO and files */
typedef enum SDL_IOWhence { SDL_IO_SEEK_SET, SDL_IO_SEEK_CUR, SDL_IO_SEEK_END } SDL_IOWhence;
SDL_IOStream *SDL_IOFromFile(const char *file, const char *mode);
bool SDL_CloseIO(SDL_IOStream *ctx);
Sint64 SDL_GetIOSize(SDL_IOStream *ctx);
size_t SDL_ReadIO(SDL_IOStream *ctx, void *ptr, size_t size);
size_t SDL_WriteIO(SDL_IOStream *ctx, const void *ptr, size_t size);
Sint64 SDL_SeekIO(SDL_IOStream *ctx, Sint64 offset, SDL_IOWhence whence);
size_t SDL_IOprintf(SDL_IOStream *ctx, const char *fmt, ...);
void *SDL_LoadFile(const char *file, size_t *datasize);
bool SDL_RemovePath(const char *path);
bool SDL_ShowSimpleMessageBox(Uint32 flags, const char *title, const char *message, SDL_Window *window);

/* windows and cursor */
SDL_Window *SDL_CreateWindow(const char *title, int w, int h, Uint32 flags);
void SDL_DestroyWindow(SDL_Window *win);
bool SDL_HideWindow(SDL_Window *win);
bool SDL_RaiseWindow(SDL_Window *win);
bool SDL_SetWindowTitle(SDL_Window *win, const char *title);
bool SDL_ShowCursor(void);
bool SDL_HideCursor(void);
SDL_DisplayID SDL_GetPrimaryDisplay(void);

/* events: none are generated on the Vita yet (phase 3 maps sceCtrl and the touch panel) */
bool SDL_PollEvent(SDL_Event *event);
void SDL_PumpEvents(void);
#define SDL_EVENT_QUIT                       0x100u
#define SDL_EVENT_TERMINATING                0x101u
#define SDL_EVENT_WILL_ENTER_BACKGROUND      0x103u
#define SDL_EVENT_DID_ENTER_BACKGROUND       0x104u
#define SDL_EVENT_WILL_ENTER_FOREGROUND      0x105u
#define SDL_EVENT_DID_ENTER_FOREGROUND       0x106u
#define SDL_EVENT_KEY_UP                     0x301u
#define SDL_EVENT_MOUSE_WHEEL                0x403u
#define SDL_EVENT_WINDOW_CLOSE_REQUESTED     0x210u
#define SDL_EVENT_WINDOW_FOCUS_GAINED        0x20Eu
#define SDL_EVENT_WINDOW_FOCUS_LOST          0x20Fu
#define SDL_EVENT_GAMEPAD_ADDED              0x650u
#define SDL_EVENT_GAMEPAD_REMOVED            0x651u

/* keyboard: names and modifiers */
typedef Uint32 SDL_Keycode;
typedef Uint16 SDL_Keymod;
#define SDL_KMOD_CTRL 0x00C0u
#define SDL_KMOD_ALT  0x0300u
SDL_Keycode SDL_GetKeyFromScancode(SDL_Scancode scancode, SDL_Keymod modstate, bool key_event);
const char *SDL_GetScancodeName(SDL_Scancode scancode);
SDL_Scancode SDL_GetScancodeFromName(const char *name);
#define SDL_SCANCODE_1 30
#define SDL_SCANCODE_2 31
#define SDL_SCANCODE_3 32
#define SDL_SCANCODE_4 33
#define SDL_SCANCODE_5 34
#define SDL_SCANCODE_6 35
#define SDL_SCANCODE_7 36
#define SDL_SCANCODE_8 37
#define SDL_SCANCODE_9 38
#define SDL_SCANCODE_0 39
#define SDL_SCANCODE_RETURN 40
#define SDL_SCANCODE_ESCAPE 41
#define SDL_SCANCODE_TAB 43
#define SDL_SCANCODE_MINUS 45
#define SDL_SCANCODE_EQUALS 46
#define SDL_SCANCODE_LEFTBRACKET 47
#define SDL_SCANCODE_RIGHTBRACKET 48
#define SDL_SCANCODE_BACKSLASH 49
#define SDL_SCANCODE_NONUSBACKSLASH 50
#define SDL_SCANCODE_SEMICOLON 51
#define SDL_SCANCODE_APOSTROPHE 52
#define SDL_SCANCODE_GRAVE 53
#define SDL_SCANCODE_COMMA 54
#define SDL_SCANCODE_PERIOD 55
#define SDL_SCANCODE_SLASH 56
#define SDL_SCANCODE_CAPSLOCK 57
#define SDL_SCANCODE_F1 58
#define SDL_SCANCODE_F2 59
#define SDL_SCANCODE_F3 60
#define SDL_SCANCODE_F4 61
#define SDL_SCANCODE_F5 62
#define SDL_SCANCODE_F6 63
#define SDL_SCANCODE_F7 64
#define SDL_SCANCODE_F8 65
#define SDL_SCANCODE_F9 66
#define SDL_SCANCODE_F10 67
#define SDL_SCANCODE_F11 68
#define SDL_SCANCODE_F12 69
#define SDL_SCANCODE_PRINTSCREEN 70
#define SDL_SCANCODE_SCROLLLOCK 71
#define SDL_SCANCODE_PAUSE 72
#define SDL_SCANCODE_INSERT 73
#define SDL_SCANCODE_HOME 74
#define SDL_SCANCODE_PAGEUP 75
#define SDL_SCANCODE_END 77
#define SDL_SCANCODE_PAGEDOWN 78
#define SDL_SCANCODE_NUMLOCKCLEAR 83
#define SDL_SCANCODE_KP_DIVIDE 84
#define SDL_SCANCODE_KP_MULTIPLY 85
#define SDL_SCANCODE_KP_MINUS 86
#define SDL_SCANCODE_KP_PLUS 87
#define SDL_SCANCODE_KP_ENTER 88
#define SDL_SCANCODE_KP_1 89
#define SDL_SCANCODE_KP_2 90
#define SDL_SCANCODE_KP_3 91
#define SDL_SCANCODE_KP_4 92
#define SDL_SCANCODE_KP_5 93
#define SDL_SCANCODE_KP_6 94
#define SDL_SCANCODE_KP_7 95
#define SDL_SCANCODE_KP_8 96
#define SDL_SCANCODE_KP_9 97
#define SDL_SCANCODE_KP_0 98
#define SDL_SCANCODE_KP_PERIOD 99
#define SDL_SCANCODE_APPLICATION 101
#define SDL_SCANCODE_LCTRL 224
#define SDL_SCANCODE_LSHIFT 225
#define SDL_SCANCODE_LALT 226
#define SDL_SCANCODE_LGUI 227
#define SDL_SCANCODE_RCTRL 228
#define SDL_SCANCODE_RSHIFT 229
#define SDL_SCANCODE_RALT 230
#define SDL_SCANCODE_RGUI 231
#define SDL_SCANCODE_COUNT 512

/* gamepads: none are connected on the Vita yet (phase 3 maps sceCtrl) */
typedef enum SDL_GamepadButton {
    SDL_GAMEPAD_BUTTON_INVALID = -1,
    SDL_GAMEPAD_BUTTON_SOUTH = 0, SDL_GAMEPAD_BUTTON_EAST, SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_NORTH,
    SDL_GAMEPAD_BUTTON_BACK, SDL_GAMEPAD_BUTTON_GUIDE, SDL_GAMEPAD_BUTTON_START,
    SDL_GAMEPAD_BUTTON_LEFT_STICK, SDL_GAMEPAD_BUTTON_RIGHT_STICK,
    SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,
    SDL_GAMEPAD_BUTTON_DPAD_UP, SDL_GAMEPAD_BUTTON_DPAD_DOWN,
    SDL_GAMEPAD_BUTTON_DPAD_LEFT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT
} SDL_GamepadButton;
SDL_Gamepad *SDL_OpenGamepad(SDL_JoystickID instance_id);
void SDL_CloseGamepad(SDL_Gamepad *gamepad);
Uint8 SDL_GetGamepadButton(SDL_Gamepad *gamepad, SDL_GamepadButton button);
SDL_JoystickID SDL_GetGamepadID(SDL_Gamepad *gamepad);
const char *SDL_GetGamepadName(SDL_Gamepad *gamepad);
SDL_PropertiesID SDL_GetGamepadProperties(SDL_Gamepad *gamepad);
int SDL_GetGamepadConnectionState(SDL_Gamepad *gamepad);
bool SDL_RumbleGamepad(SDL_Gamepad *gamepad, Uint16 low_frequency_rumble, Uint16 high_frequency_rumble, Uint32 duration_ms);

/* force feedback: no haptic devices on the Vita */
typedef Uint32 SDL_HapticID;
typedef struct SDL_Haptic SDL_Haptic;
SDL_HapticID *SDL_GetHaptics(int *count);
const char *SDL_GetHapticNameForID(SDL_HapticID instance_id);
SDL_Haptic *SDL_OpenHaptic(SDL_HapticID instance_id);
void SDL_CloseHaptic(SDL_Haptic *haptic);
bool SDL_InitHapticRumble(SDL_Haptic *haptic);
bool SDL_PlayHapticRumble(SDL_Haptic *haptic, float strength, Uint32 length);

#ifdef __cplusplus
}
#endif

#endif /* GTA2_VITA_SDL3_SDL_H */

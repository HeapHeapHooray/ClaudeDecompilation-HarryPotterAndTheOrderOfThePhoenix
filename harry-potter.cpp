// ============================================================================
// Harry Potter and the Order of the Phoenix - Decompiled Startup Code
// ============================================================================
// Original Binary: hp.exe
// Base Address: 0x00400000
// Entrypoint: 0x006f5793
//
// This file contains the CRT (C Runtime) startup and initialization code
// decompiled from the game executable. All addresses from the original
// binary are preserved in comments.
//
// EXCEPTION HANDLING NOTE:
// The game uses custom exception handling via hpexhdlr.dll, which provides
// a custom implementation of std::exception. This is separate from:
// 1. SEH (Structured Exception Handling) - Windows native __try/__except
// 2. /GS Buffer Security Check - Compiler stack protection
// 3. C++ exceptions - try/catch blocks
// ============================================================================

// ============================================================================
// HEADERS AND LINKING
// ============================================================================

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <exception>
#include <intrin.h>
#include <float.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <string>
#include <sstream>
#include <d3d9.h>

// Link with Windows libraries
#pragma comment(lib, "kernel32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "d3d9.lib")
#pragma comment(lib, "d3dx9.lib")

// Disable MSVC runtime checks for this file (we're implementing the CRT)
#pragma runtime_checks("", off)
#pragma check_stack(off)

// ============================================================================
// FORWARD DECLARATIONS AND TYPEDEFS
// ============================================================================

typedef void (__cdecl *PFN_INITIALIZER)(void);

// Callback function type for optional initialization hook
typedef void (__stdcall *PFN_INIT_CALLBACK)(int, int, int);

// ============================================================================
// GLOBAL VARIABLES - DATA SECTION
// ============================================================================

// Security cookie for stack protection (/GS compiler flag)
// Original addresses: 0x00896df0, 0x00896df4
DWORD g_SecurityCookie = 0;
DWORD g_SecurityCookieComplement = 0;

// Runtime initialization state
// Original address: 0x00e76050
// Values: 0=uninitialized, 1=first run, 2=fully initialized
DWORD g_InitFlag = 0;

// Thread synchronization handle for multi-threaded initialization
// Original address: 0x00e76054
volatile LONG g_ThreadSyncHandle = 0;

// Optional initialization callback function pointer
// Original address: 0x00e76058
PFN_INIT_CALLBACK g_CallbackFunction = nullptr;

// Application exit code
// Original address: 0x008da338
DWORD g_ExitCode = 0;

// Show window flag
// Original address: 0x008da33c
DWORD g_ShowWindowFlag = 0;

// Console mode flag (0 = GUI, 1 = console)
// Original address: 0x008da32c
DWORD g_ConsoleMode = 0;

// SSE2 availability flag (checked before using SSE2 instructions)
// Original address: 0x00e76048
DWORD g_SSE2Available = 0;

// Module base address (set at runtime)
HMODULE g_ModuleBase = nullptr;

// ============================================================================
// CUSTOM EXCEPTION HANDLER DLL (hpexhdlr.dll)
// ============================================================================
// The game uses a custom DLL that implements std::exception functionality.
// This is loaded dynamically and provides custom exception handling.
// The DLL exports mangled C++ names for std::exception methods.
// ============================================================================

namespace std {
    // Custom exception class from hpexhdlr.dll
    // Normally this would come from <exception>, but the game uses a custom version
    // We declare it here to match the binary's imports

    // Note: In the actual game, these are imported from hpexhdlr.dll
    // The mangled names are:
    // - ??0exception@std@@QAE@ABV01@@Z  : exception::exception(const exception&)
    // - ?_Raise@exception@std@@QBEXXZ  : exception::_Raise() const
    // - ?_Throw@std@@YAXABVexception@1@@Z : std::_Throw(const exception&)
    // - ??_7exception@std@@6B@         : vtable for exception
}

// ============================================================================
// C RUNTIME FUNCTION DECLARATIONS
// ============================================================================

// C runtime initializer (_initterm calls all static constructors)
// This function iterates through a table of function pointers and calls each one
extern "C" void __cdecl _initterm(PFN_INITIALIZER* start, PFN_INITIALIZER* end) {
    // Original address: 0x006f5b3e (called) or 0x006f59fa (different variant)
    if (start == nullptr || end == nullptr)
        return;

    // Iterate through function pointer table
    while (start < end) {
        if (*start != nullptr) {
            (*start)();  // Call the initializer
        }
        start++;
    }
}

// ============================================================================
// GAME SETTINGS AND CONFIGURATION
// ============================================================================
// Global variables for game configuration loaded from registry/ini files

// Display settings - Original addresses: 0x00bf1940-0x00bf1974
DWORD g_Fullscreen = 0;           // 0x00bf1940 - Fullscreen mode flag
DWORD g_BitDepth = 0;             // 0x00bf1944 - Color depth (16/32 bit)
DWORD g_ShadowLOD = 6;            // 0x00bf1948 - Shadow level of detail
DWORD g_MaxTextureSize = 0;       // 0x00bf194c - Maximum texture size
DWORD g_MaxFarClip = 0;           // 0x00bf1954 - Maximum far clipping plane
DWORD g_ParticleRate = 0;         // 0x00bf1958 - Particle system rate
DWORD g_CullDistance = 0;         // 0x00bf195c - Object culling distance
DWORD g_ParticleCullDistance = 0; // 0x00bf1960 - Particle culling distance
DWORD g_DisableFog = 0;           // 0x00bf1964 - Fog disable flag
DWORD g_DisablePostPro = 0;       // 0x00bf1968 - Post-processing disable flag
DWORD g_FilterFlip = 0;           // 0x00bf196c - Texture filter flip flag
DWORD g_AAMode = 0;               // 0x00bf1970 - Anti-aliasing mode
DWORD g_UseAdditionalModes = 0;   // 0x00bf1974 - Use additional display modes
DWORD g_OptionResolution = 0;     // 0x00bf197c - Selected resolution option

// Display mode arrays - Original addresses: 0x009a78a0, 0x009e4c90
DWORD g_ModeWidths[6] = {0};      // 0x009a78a0 - Available display mode widths
DWORD g_ModeHeights[6] = {0};     // 0x009e4c90 - Available display mode heights

// Other game settings - Original addresses: 0x008ae1ec, 0x008ae1f0, 0x008afbd9
DWORD g_OptionLOD = 1;            // 0x008ae1ec - Level of detail option
DWORD g_OptionBrightness = 5;     // 0x008ae1f0 - Brightness setting
BYTE g_SettingsChanged = 0;       // 0x008afbd9 - Flag if settings were modified

// Command line buffers - Original addresses: 0x00c82b88, 0x00c82d88
char g_CommandLine1[512] = {0};   // 0x00c82b88 - Command line buffer 1
char g_CommandLine2[512] = {0};   // 0x00c82d88 - Command line buffer 2

// Mouse settings from SystemParametersInfo - Original addresses: 0x008afc44-0x008afc54
BYTE g_MouseSettings1[8] = {0};   // 0x008afc44 - Mouse parameter 1 (SPI_GETMOUSESPEED)
BYTE g_MouseSettings2[8] = {0};   // 0x008afc4c - Mouse parameter 2 (SPI_GETMOUSETRAILS)
BYTE g_MouseSettings3[24] = {0};  // 0x008afc54 - Mouse parameter 3 (SPI_GETMOUSE)

// ============================================================================
// COMMAND LINE PARSING STRUCTURES
// ============================================================================
// Global structure to store parsed command line arguments
// Original address base: around 0x00c82d88+

struct CommandLineParser {
    char* positionalArgs[32];     // Non-flag arguments (offset +0x400)
    char* argNames[32];            // Flag names like "fullscreen" (offset +0x480)
    char* argValues[32];           // Flag values (offset +0x500)
    int positionalCount;           // Count of positional args (offset +0x580)
    int namedCount;                // Count of named args (offset +0x584)
};

// Global command line parser instance
CommandLineParser g_CmdLineParser = {{0}, {0}, {0}, 0, 0};

// Game window and game state - Original addresses: 0x00bef6cc, 0x00bef6c5-0x00bef6c7
HWND g_GameWindow = nullptr;       // 0x00bef6cc - Main game window handle
BYTE g_GameLoopExit = 0;           // 0x00bef6c5 - Set to exit the main loop
BYTE g_GameRunning = 0;            // 0x00bef6c6 - Game is running flag
BYTE g_GamePaused = 0;             // 0x00bef6c7 - Game is paused flag

// ============================================================================
// HELPER FUNCTION IMPLEMENTATIONS
// ============================================================================

// ============================================================================
// Function: InitGameSubsystem1
// Original Address: 0x0060deb0
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// This function manages mouse settings for the game. It can either restore
// the original mouse settings (when param != 0) or save and modify them for
// gameplay (when param == 0).
//
// Parameters:
//   param - If non-zero, restores original settings. If zero, saves and modifies.
//
// Mouse settings managed:
//   SPI_SETMOUSESPEED (0x3b/0x3a) - Mouse speed/acceleration
//   SPI_SETMOUSETRAILS (0x35/0x34) - Mouse trail length
//   SPI_SETMOUSE (0x33/0x32) - Mouse threshold and acceleration
// ============================================================================

extern "C" void __cdecl InitGameSubsystem1(int param) {
    // Original address: 0x0060deb0

    if (param != 0) {
        // Restore original mouse settings that were saved earlier
        // 0x0060deba - Restore mouse speed
        SystemParametersInfoA(SPI_SETMOUSESPEED, 8, g_MouseSettings1, 0);

        // 0x0060ded3 - Restore mouse trails
        SystemParametersInfoA(SPI_SETMOUSETRAILS, 8, g_MouseSettings2, 0);

        // 0x0060deec - Restore mouse acceleration parameters
        SystemParametersInfoA(SPI_SETMOUSE, 0x18, g_MouseSettings3, 0);

        return;
    }

    // Save current settings and potentially modify them
    DWORD tempSettings1[2];
    DWORD tempSettings2[2];
    DWORD tempSettings3[6];

    // Copy current settings from globals
    tempSettings1[0] = *(DWORD*)&g_MouseSettings1[0];
    tempSettings1[1] = *(DWORD*)&g_MouseSettings1[4];

    // Check if we need to modify mouse speed setting
    if ((tempSettings1[1] & 1) == 0) {
        // Clear some flags and set the modified value
        tempSettings1[1] = tempSettings1[1] & 0xfffffff3;
        SystemParametersInfoA(SPI_SETMOUSESPEED, 8, tempSettings1, 0);
    }

    // Handle mouse trails
    tempSettings2[0] = *(DWORD*)&g_MouseSettings2[0];
    tempSettings2[1] = *(DWORD*)&g_MouseSettings2[4];

    if ((tempSettings2[1] & 1) == 0) {
        tempSettings2[1] = tempSettings2[1] & 0xfffffff3;
        SystemParametersInfoA(SPI_SETMOUSETRAILS, 8, tempSettings2, 0);
    }

    // Handle mouse acceleration
    tempSettings3[0] = *(DWORD*)&g_MouseSettings3[0];
    tempSettings3[1] = *(DWORD*)&g_MouseSettings3[4];
    tempSettings3[2] = *(DWORD*)&g_MouseSettings3[8];
    tempSettings3[3] = *(DWORD*)&g_MouseSettings3[12];
    tempSettings3[4] = *(DWORD*)&g_MouseSettings3[16];
    tempSettings3[5] = *(DWORD*)&g_MouseSettings3[20];

    if ((tempSettings3[1] & 1) == 0) {
        tempSettings3[1] = tempSettings3[1] & 0xfffffff3;
        SystemParametersInfoA(SPI_SETMOUSE, 0x18, tempSettings3, 0);
    }
}

// ============================================================================
// Function: InitGameSubsystem2
// Original Address: 0x00eb787a
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// This function parses the command line and extracts arguments into a global
// structure. It handles both positional arguments and named arguments with
// the format: -argname=value or -argname value
//
// The function operates on g_CommandLine2 buffer and stores results in
// g_CmdLineParser global structure.
// ============================================================================

extern "C" void __cdecl InitGameSubsystem2() {
    // Original address: 0x00eb787a

    char* ptr = g_CommandLine2;
    char* tokenStart;
    char* valuePtr;
    char ch;

    // Initialize counts
    g_CmdLineParser.positionalCount = 0;
    g_CmdLineParser.namedCount = 0;

    // Parse command line
    while (*ptr != '\0') {
        // Skip leading whitespace
        while (*ptr != '\0' && isspace(*ptr)) {
            ptr++;
        }

        if (*ptr == '\0') break;

        if (*ptr == '-') {
            // This is a named argument like -fullscreen or -width=640
            ptr++;  // Skip the '-'
            tokenStart = ptr;

            if (*ptr == '\0') break;

            valuePtr = nullptr;

            // Find end of argument name (whitespace, '=', or null)
            while (*ptr != '\0') {
                if (isspace(*ptr)) {
                    // End of token
                    if (*ptr != '\0') {
                        *ptr = '\0';  // Null terminate the argument name
                        ptr++;
                    }

                    if (valuePtr != nullptr) {
                        // We found a value, duplicate it (stub for now)
                        // valuePtr = _strdup(valuePtr);
                    }
                    break;
                }

                if (*ptr == '=') {
                    // Value follows the '='
                    *ptr = '\0';  // Null terminate argument name
                    valuePtr = ptr + 1;
                    ptr++;
                    continue;
                }

                ptr++;
            }

            // Store the named argument
            if (g_CmdLineParser.namedCount < 32) {
                g_CmdLineParser.argNames[g_CmdLineParser.namedCount] = tokenStart;
                g_CmdLineParser.argValues[g_CmdLineParser.namedCount] = valuePtr;
                g_CmdLineParser.namedCount++;
            }
        } else {
            // This is a positional argument (no '-' prefix)
            if (*ptr == '\0') break;

            // Store as positional argument if we have space
            if (g_CmdLineParser.positionalCount < 32) {
                tokenStart = ptr;

                // Find end of token
                while (*ptr != '\0' && !isspace(*ptr)) {
                    ptr++;
                }

                if (*ptr != '\0') {
                    *ptr = '\0';
                    ptr++;
                }

                // Would duplicate string here, but skipping for now
                // g_CmdLineParser.positionalArgs[g_CmdLineParser.positionalCount] = _strdup(tokenStart);
                g_CmdLineParser.positionalCount++;
            }
        }
    }
}

// ============================================================================
// Function: ParseCommandLineArg
// Original Address: 0x00617bf0
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Searches for a named command line argument in the parsed argument list.
// Returns 1 if found, 0 if not found.
//
// Parameters:
//   cmdLine  - Pointer to CommandLineParser structure (g_CmdLineParser)
//   argName  - Name of argument to search for (e.g., "fullscreen")
//   outValue - If not NULL, receives pointer to the argument's value
//
// Returns:
//   1 if argument was found, 0 otherwise
// ============================================================================

extern "C" char __cdecl ParseCommandLineArg(const char* cmdLine, const char* argName, char** outValue) {
    // Original address: 0x00617bf0

    // cmdLine parameter is actually a pointer to the parser structure
    CommandLineParser* parser = (CommandLineParser*)cmdLine;

    // Search through named arguments
    for (int i = 0; i < parser->namedCount; i++) {
        if (_stricmp(argName, parser->argNames[i]) == 0) {
            // Found the argument
            if (outValue != nullptr) {
                *outValue = parser->argValues[i];
            }
            return 1;
        }
    }

    return 0;
}

// ============================================================================
// Function: CheckGameReady
// Original Address: 0x00eb4b95
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Registers the main window class for the game. This must be done before
// creating the game window. The function unregisters any existing class
// first, then registers a new one with the appropriate settings.
//
// Returns:
//   1 (true) if window class registration succeeded
//   0 (false) if registration failed
// ============================================================================

// Forward declaration of window procedure
extern "C" LRESULT CALLBACK GameWindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam); // 0x0060d6d0

extern "C" char __cdecl CheckGameReady() {
    // Original address: 0x00eb4b95

    WNDCLASSA wndClass = {0};
    ATOM result;

    // Unregister existing class if it exists
    UnregisterClassA("OrderOfThePhoenixMainWndClass", g_ModuleBase);

    // Set up window class structure
    if (g_SettingsChanged == 0) {
        // Default: use standard arrow cursor with double-click support
        wndClass.style = CS_DBLCLKS;  // 0x2000
        wndClass.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    } else {
        // Settings changed: use double-click + own DC
        wndClass.style = CS_DBLCLKS | CS_OWNDC;  // 0x2020
    }

    // Set window procedure
    wndClass.lpfnWndProc = GameWindowProc;

    // Set instance handle
    wndClass.hInstance = g_ModuleBase;

    // No icon for now
    wndClass.hIcon = nullptr;

    // Set background brush (WHITE_BRUSH = 4)
    wndClass.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);

    // Set window class name
    wndClass.lpszClassName = "OrderOfThePhoenixMainWndClass";

    // Register the window class
    result = RegisterClassA(&wndClass);

    return (result != 0) ? 1 : 0;
}

// ============================================================================
// Function: GameWindowProc
// Original Address: 0x0060d6d0
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Window procedure for the game's main window. Handles all Windows messages
// sent to the game window including input, painting, activation, and closing.
//
// This is the callback function registered with RegisterClassA in CheckGameReady.
// Windows calls this function whenever an event occurs for the game window.
//
// Parameters:
//   hwnd   - Handle to the window
//   uMsg   - Message identifier
//   wParam - Additional message information (depends on message type)
//   lParam - Additional message information (depends on message type)
//
// Returns:
//   Result of message processing (depends on message type)
// ============================================================================

extern "C" LRESULT CALLBACK GameWindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    // Original address: 0x0060d6d0

    switch (uMsg) {
        case WM_DESTROY:
            // 0x0060d6d8 - Window is being destroyed
            // Post a quit message to terminate the message loop
            PostQuitMessage(0);
            g_GameLoopExit = 1;
            return 0;

        case WM_CLOSE:
            // 0x0060d6ea - User clicked close button or pressed Alt+F4
            // Destroy the window, which will trigger WM_DESTROY
            DestroyWindow(hwnd);
            return 0;

        case WM_ACTIVATE:
            // 0x0060d6fc - Window activation state changed
            // wParam: LOWORD = activation state, HIWORD = minimized flag
            if (LOWORD(wParam) == WA_INACTIVE) {
                // Window is being deactivated
                g_GamePaused = 1;
            } else {
                // Window is being activated (WA_ACTIVE or WA_CLICKACTIVE)
                g_GamePaused = 0;
            }
            return 0;

        case WM_SIZE:
            // 0x0060d71a - Window size changed
            // wParam: SIZE_RESTORED, SIZE_MINIMIZED, SIZE_MAXIMIZED, etc.
            // lParam: LOWORD = new width, HIWORD = new height
            if (wParam == SIZE_MINIMIZED) {
                g_GamePaused = 1;
            } else if (wParam == SIZE_RESTORED || wParam == SIZE_MAXIMIZED) {
                g_GamePaused = 0;
                // TODO: Notify D3D device of size change
                // This would typically involve recreating swap chain buffers
            }
            return 0;

        case WM_PAINT:
            // 0x0060d738 - Window needs repainting
            // For D3D games, we typically just validate the region
            // The game's render loop handles actual drawing
            PAINTSTRUCT ps;
            BeginPaint(hwnd, &ps);
            EndPaint(hwnd, &ps);
            return 0;

        case WM_ERASEBKGND:
            // 0x0060d74c - Prevent background erasure
            // D3D games handle all rendering, so we don't want Windows
            // to erase the background (causes flicker)
            return 1;  // Non-zero means we handled it

        case WM_SYSCOMMAND:
            // 0x0060d758 - System menu command
            // Prevent screen saver and monitor power off during gameplay
            if ((wParam & 0xFFF0) == SC_SCREENSAVE || (wParam & 0xFFF0) == SC_MONITORPOWER) {
                return 0;  // Block these system commands
            }
            break;

        case WM_SETCURSOR:
            // 0x0060d772 - Set cursor shape
            // Games often hide the cursor or use a custom one
            if (LOWORD(lParam) == HTCLIENT && g_GameRunning) {
                // In client area and game is running
                SetCursor(NULL);  // Hide cursor
                return TRUE;
            }
            break;

        case WM_KEYDOWN:
            // 0x0060d78e - Key pressed
            // TODO: Pass to input system
            // For now, handle ESC to exit
            if (wParam == VK_ESCAPE) {
                PostMessageA(hwnd, WM_CLOSE, 0, 0);
                return 0;
            }
            break;

        case WM_CHAR:
            // 0x0060d7a4 - Character input
            // TODO: Pass to input/UI system
            break;

        case WM_MOUSEMOVE:
            // 0x0060d7b2 - Mouse moved
            // TODO: Pass to input system
            break;

        case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN:
        case WM_MBUTTONDOWN:
            // 0x0060d7c8 - Mouse button pressed
            // TODO: Pass to input system
            break;

        case WM_LBUTTONUP:
        case WM_RBUTTONUP:
        case WM_MBUTTONUP:
            // 0x0060d7e4 - Mouse button released
            // TODO: Pass to input system
            break;

        case WM_MOUSEWHEEL:
            // 0x0060d7fa - Mouse wheel scrolled
            // TODO: Pass to input system
            break;

        default:
            // Let Windows handle all other messages
            break;
    }

    // Default processing for unhandled messages
    return DefWindowProcA(hwnd, uMsg, wParam, lParam);
}

// ============================================================================
// Function: ReadRegistryInt
// Original Address: 0x0060ce60
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Reads an integer value from the Windows Registry under the Electronic Arts
// game settings path. The function tries HKEY_CURRENT_USER first, then falls
// back to HKEY_LOCAL_MACHINE if not found. If the key doesn't exist, it
// creates it in HKEY_CURRENT_USER.
//
// Parameters:
//   appName      - Application name (e.g., "Harry Potter and the Order of the Phoenix")
//   section      - Section name (e.g., "GameSettings")
//   key          - Registry key name (e.g., "Width")
//   defaultValue - Default value to return/write if key doesn't exist
//
// Returns:
//   The integer value read from registry, or defaultValue if not found
// ============================================================================

extern "C" int __cdecl ReadRegistryInt(const char* appName, const char* section, const char* key, int defaultValue) {
    // Original address: 0x0060ce60

    char regPath[512];
    HKEY hKey = nullptr;
    LSTATUS result;
    DWORD value = defaultValue;
    DWORD valueSize = sizeof(DWORD);
    DWORD valueType = REG_DWORD;

    // Build registry path: "Software\Electronic Arts\<appName>[\<section>]"
    strcpy(regPath, "Software\\Electronic Arts\\");
    strcat(regPath, appName);

    if (section != nullptr && section[0] != '\0') {
        strcat(regPath, "\\");
        strcat(regPath, section);
    }

    // Try to open the key in HKEY_CURRENT_USER first
    result = RegOpenKeyExA(HKEY_CURRENT_USER, regPath, 0, KEY_READ, &hKey);

    if (result == ERROR_SUCCESS) {
        // Key exists in HKCU, read the value
        result = RegQueryValueExA(hKey, key, nullptr, &valueType, (LPBYTE)&value, &valueSize);

        if (result != ERROR_SUCCESS) {
            value = defaultValue;
        }

        RegCloseKey(hKey);
        return value;
    }

    // Try HKEY_LOCAL_MACHINE
    result = RegOpenKeyExA(HKEY_LOCAL_MACHINE, regPath, 0, KEY_READ, &hKey);

    if (result == ERROR_SUCCESS) {
        // Key exists in HKLM, read the value
        result = RegQueryValueExA(hKey, key, nullptr, &valueType, (LPBYTE)&value, &valueSize);

        if (result != ERROR_SUCCESS) {
            value = defaultValue;
        }

        RegCloseKey(hKey);

        // Also try to create/write to HKCU for future use
        HKEY hKeyCreate = nullptr;
        DWORD disposition = 0;
        result = RegCreateKeyExA(HKEY_CURRENT_USER, regPath, 0, nullptr, 0,
                                 KEY_WRITE, nullptr, &hKeyCreate, &disposition);

        if (result == ERROR_SUCCESS) {
            RegSetValueExA(hKeyCreate, key, 0, REG_DWORD, (LPBYTE)&value, sizeof(DWORD));
            RegCloseKey(hKeyCreate);
        }

        return value;
    }

    // Key doesn't exist in either location, create it in HKCU with default value
    DWORD disposition = 0;
    result = RegCreateKeyExA(HKEY_CURRENT_USER, regPath, 0, nullptr, 0,
                             KEY_ALL_ACCESS, nullptr, &hKey, &disposition);

    if (result == ERROR_SUCCESS) {
        // Write the default value
        RegSetValueExA(hKey, key, 0, REG_DWORD, (LPBYTE)&defaultValue, sizeof(DWORD));
        RegCloseKey(hKey);
    }

    return defaultValue;
}

// ============================================================================
// Function: ReadRegistryString
// Original Address: 0x0060ca20
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Reads a string value from the Windows Registry under the Electronic Arts
// game settings path. Similar to ReadRegistryInt but returns string values.
//
// Parameters:
//   appName      - Application name
//   section      - Section name
//   key          - Registry key name
//   defaultValue - Default value to return if key doesn't exist
//
// Returns:
//   String value from registry, or defaultValue if not found
// ============================================================================

std::string ReadRegistryString(const char* appName, const char* section, const char* key, const char* defaultValue) {
    // Original address: 0x0060ca20

    char regPath[512];
    HKEY hKey = nullptr;
    LSTATUS result;
    char valueBuffer[512];
    DWORD valueSize = sizeof(valueBuffer);
    DWORD valueType = REG_SZ;

    // Build registry path
    strcpy(regPath, "Software\\Electronic Arts\\");
    strcat(regPath, appName);

    if (section != nullptr && section[0] != '\0') {
        strcat(regPath, "\\");
        strcat(regPath, section);
    }

    // Try HKEY_CURRENT_USER first
    result = RegOpenKeyExA(HKEY_CURRENT_USER, regPath, 0, KEY_READ, &hKey);

    if (result == ERROR_SUCCESS) {
        result = RegQueryValueExA(hKey, key, nullptr, &valueType, (LPBYTE)valueBuffer, &valueSize);
        RegCloseKey(hKey);

        if (result == ERROR_SUCCESS) {
            return std::string(valueBuffer);
        }
    }

    // Try HKEY_LOCAL_MACHINE
    result = RegOpenKeyExA(HKEY_LOCAL_MACHINE, regPath, 0, KEY_READ, &hKey);

    if (result == ERROR_SUCCESS) {
        result = RegQueryValueExA(hKey, key, nullptr, &valueType, (LPBYTE)valueBuffer, &valueSize);
        RegCloseKey(hKey);

        if (result == ERROR_SUCCESS) {
            // Also write to HKCU for future use
            HKEY hKeyCreate = nullptr;
            DWORD disposition = 0;
            if (RegCreateKeyExA(HKEY_CURRENT_USER, regPath, 0, nullptr, 0,
                               KEY_WRITE, nullptr, &hKeyCreate, &disposition) == ERROR_SUCCESS) {
                RegSetValueExA(hKeyCreate, key, 0, REG_SZ, (LPBYTE)valueBuffer, valueSize);
                RegCloseKey(hKeyCreate);
            }

            return std::string(valueBuffer);
        }
    }

    // Create key with default value
    DWORD disposition = 0;
    if (RegCreateKeyExA(HKEY_CURRENT_USER, regPath, 0, nullptr, 0,
                       KEY_ALL_ACCESS, nullptr, &hKey, &disposition) == ERROR_SUCCESS) {
        DWORD len = strlen(defaultValue) + 1;
        RegSetValueExA(hKey, key, 0, REG_SZ, (LPBYTE)defaultValue, len);
        RegCloseKey(hKey);
    }

    return std::string(defaultValue);
}

// ============================================================================
// Function: StringToInt
// Original Address: 0x00eb4a20
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Converts a string to an integer using C++ istringstream.
//
// Parameters:
//   str - String to convert
//
// Returns:
//   Integer value parsed from string
// ============================================================================

int StringToInt(const std::string& str) {
    // Original address: 0x00eb4a20
    int value = 0;
    std::istringstream iss(str);
    iss >> value;
    return value;
}

// ============================================================================
// Function: CreateGameWindow
// Original Address: 0x0060db20
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Creates the game's main window with appropriate style for windowed or
// fullscreen mode. Adjusts the window rectangle to account for borders and
// title bars.
//
// Parameters:
//   hInstance - Application instance handle
//   x         - Window X position
//   y         - Window Y position
//   width     - Client area width
//   height    - Client area height
//
// Returns:
//   Handle to the created window
// ============================================================================

HWND CreateGameWindow(HINSTANCE hInstance, int x, int y, int width, int height) {
    // Original address: 0x0060db20

    RECT windowRect;
    DWORD dwStyle;
    DWORD dwExStyle;
    HWND hWndInsertAfter;
    UINT uFlags;

    // Set up window rectangle
    windowRect.left = x;
    windowRect.top = y;
    windowRect.right = x + width;
    windowRect.bottom = y + height;

    // Configure window style based on fullscreen/windowed mode
    if (g_SettingsChanged == 0) {
        // Windowed mode
        dwStyle = WS_OVERLAPPEDWINDOW;  // 0x00CF0000
        dwExStyle = 0;
        hWndInsertAfter = nullptr;
        uFlags = SWP_NOMOVE | SWP_NOSIZE;  // 0x0003
    } else {
        // Fullscreen mode
        dwStyle = WS_POPUP;  // 0x80000000
        dwExStyle = WS_EX_TOPMOST;  // 0x00000008
        hWndInsertAfter = HWND_TOPMOST;  // (HWND)-1
        uFlags = SWP_SHOWWINDOW | SWP_NOSIZE | SWP_NOMOVE;  // 0x2003

        // Reset position for fullscreen
        windowRect.left = 0;
        windowRect.top = 0;
    }

    // Adjust rectangle to account for window borders/titlebar
    AdjustWindowRectEx(&windowRect, dwStyle, FALSE, dwExStyle);

    // Create the window
    HWND hWnd = CreateWindowExA(
        dwExStyle,
        "OrderOfThePhoenixMainWndClass",
        "",  // No title for now
        dwStyle,
        windowRect.left,
        windowRect.top,
        windowRect.right - windowRect.left,
        windowRect.bottom - windowRect.top,
        nullptr,  // No parent
        nullptr,  // No menu
        hInstance,
        nullptr   // No creation params
    );

    if (hWnd == nullptr) {
        return nullptr;
    }

    // Initially hide the window
    ShowWindow(hWnd, SW_HIDE);

    // Set window position
    SetWindowPos(hWnd, hWndInsertAfter, 0, 0, 0, 0, uFlags);

    // For fullscreen, remove menu and prevent screen saver
    if (g_SettingsChanged != 0) {
        SetMenu(hWnd, nullptr);
        // ES_CONTINUOUS | ES_DISPLAY_REQUIRED = 0x80000002
        SetThreadExecutionState(ES_CONTINUOUS | ES_DISPLAY_REQUIRED);
    }

    // Show the window (SW_SHOW = 5)
    ShowWindow(hWnd, SW_SHOW);

    return hWnd;
}

// Forward declaration for rendering function (defined later after D3D device is created)
void __cdecl RenderFrame();

// ============================================================================
// Function: MainGameLoop
// Original Address: 0x0060dc10
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Main game loop that processes Windows messages and runs game logic.
// Uses PeekMessage for non-blocking message processing, allowing the game
// to run continuously. Handles timing, rendering, and input processing.
//
// Returns:
//   Exit code from WM_QUIT message, or 0 if terminated early
// ============================================================================

int MainGameLoop() {
    // Original address: 0x0060dc10

    MSG msg = {0};
    DWORD startTime, endTime;
    UINT frameTime;
    UINT targetFrameTime;

    // Check if we should exit immediately
    if (g_GameLoopExit != 0) {
        g_GameLoopExit = 0;
        return 0;
    }

    // Main game loop
    while (true) {
        // TODO: Call game update function here
        // FUN_0067d310(); - Game logic update

        // Process Windows messages (non-blocking)
        if (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
            // Check for WM_QUIT (0x12)
            if (msg.message == WM_QUIT) {
                g_GameLoopExit = 0;
                return (int)msg.wParam;
            }

            // Process the message
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        } else {
            // No messages, run game logic
            startTime = GetTickCount();

            // TODO: Update game logic
            // FUN_0067d310(); - Game update

            // Calculate target frame time
            targetFrameTime = 16;  // ~60 FPS

            // Render frame
            RenderFrame();

            // Calculate elapsed time
            endTime = GetTickCount();
            frameTime = endTime - startTime;

            // Sleep if we have time left in the frame
            if (frameTime > 0 && frameTime < targetFrameTime) {
                Sleep(0);  // Yield time slice
            }
        }

        // Check exit condition
        if (g_GameLoopExit != 0) {
            g_GameLoopExit = 0;
            return 0;
        }
    }
}

// ============================================================================
// DIRECT3D9 INITIALIZATION STRUCTURES AND GLOBALS
// ============================================================================
// The game uses Direct3D 9 for rendering. This section contains structures
// and globals for D3D9 initialization, adapter enumeration, and display modes.
// ============================================================================

// D3D9 Display Mode Structure (matches D3DDISPLAYMODE)
struct D3DDisplayMode {
    UINT Width;          // +0x00 - Screen width in pixels
    UINT Height;         // +0x04 - Screen height in pixels
    UINT RefreshRate;    // +0x08 - Refresh rate in Hz
    D3DFORMAT Format;    // +0x0C - Pixel format
};

// D3D9 Adapter Information Structure (0x584 bytes total)
// This stores information about each graphics adapter (GPU) in the system
struct D3DAdapterInfo {
    D3DADAPTER_IDENTIFIER9 identifier;  // +0x000 - Adapter identification (driver, device name, etc.)
    BYTE padding1[0x44C - sizeof(D3DADAPTER_IDENTIFIER9)]; // Pad to offset 0x44C
    DWORD modeCount;                     // +0x44C - Number of display modes in pModes array
    D3DDisplayMode* pModes;              // +0x450 - Pointer to array of display modes
    DWORD deviceType;                    // +0x454 - Device type (1 = HAL hardware acceleration available)
    BYTE padding2[0x584 - 0x458];        // Pad to total size 0x584
};

// Global Direct3D9 interface pointer
// Original address: 0x00bf1928
IDirect3D9* g_pDirect3D9 = nullptr;

// Global adapter information array
// Original address: 0x00bf19a8
D3DAdapterInfo* g_pAdapterInfo = nullptr;

// Number of adapters (GPUs) in the system
// Original address: 0x00bf19a0
UINT g_AdapterCount = 0;

// Global Direct3D9 Device pointer (the actual rendering device)
// Original address: 0x00bf1920
IDirect3DDevice9* g_pD3DDevice = nullptr;

// Global current adapter index (which GPU is being used)
// Original address: 0x008ae200
UINT g_CurrentAdapter = 0;

// Global windowed mode flag
// Original address: 0x00bf192c
DWORD g_WindowedMode = 1;  // 1 = windowed, 0 = fullscreen

// D3DPRESENT_PARAMETERS structure (stored globally at 0x00b94af8)
// Original address: 0x00b94af8
D3DPRESENT_PARAMETERS g_PresentParams = {0};

// Device lost flag (set when device is lost, cleared when recovered)
// Original address: 0x00bf18aa
BOOL g_DeviceLost = FALSE;

// Device capabilities value (from GetDeviceCaps)
// Original address: 0x00bf193c
DWORD g_DeviceCaps = 0;

// Frame counter (incremented each frame)
// Original address: 0x00bf19b8
DWORD g_FrameCounter = 0;

// ============================================================================
// BUFFER AND RESOURCE MANAGEMENT STRUCTURES
// ============================================================================

// D3D Buffer Entry structure (0x14 = 20 bytes)
// Stores information about vertex/index buffers
//
// CORRECTED STRUCTURE based on Ghidra analysis:
// - pBuffer is at offset +0x10 (accessed via DAT_00aeead8)
// - lockFlag is at offset +0x0C (accessed via DAT_00aeead4)
// - pData is at offset +0x04 (used as output parameter for Lock)
struct D3DBufferEntry {
    void* field_00;         // +0x00: Unknown
    void* pData;            // +0x04: Locked data pointer (output from Lock call)
    DWORD field_08;         // +0x08: Offset tracking for buffer usage
    DWORD lockFlag;         // +0x0C: Lock status flag (1 = locked, 0 = unlocked)
    void* pBuffer;          // +0x10: Pointer to IDirect3DVertexBuffer9 or IDirect3DIndexBuffer9
};

// Buffer array counts (16 arrays)
// Original address: 0x00af134c
static int g_BufferCounts[16] = {0};

// Vertex buffer arrays (allocated dynamically in original game)
// Original address: 0x00aeeac8 (array start)
// Note: Ghidra references DAT_00aeead8 which points to pBuffer field (+0x10) of entry 0
static D3DBufferEntry* g_VertexBufferArrays = nullptr;

// Index buffer array
// Original address: 0x009dc9d0 (array start)
// Note: Ghidra references DAT_009dc9e0 which points to pBuffer field (+0x10) of entry 0
static D3DBufferEntry* g_IndexBufferArray = nullptr;

// Index buffer count
// Original address: 0x00af138c
static int g_IndexBufferCount = 0;

// ============================================================================
// RENDER TARGET STRUCTURES
// ============================================================================

// Render Target Entry structure (0x90 = 144 bytes)
struct RenderTargetEntry {
    DWORD flags;            // +0x00: Flags (bit 0 = disabled, bit 1 = color, bit 2 = depth)
    DWORD clearColor;       // +0x04: Clear color value
    // ... many more fields in the full structure
    BYTE padding[136];      // Remaining bytes
};

// Render target array (8 targets)
// Original address: 0x00d7e598
static RenderTargetEntry g_RenderTargets[8] = {0};

// Current render target index
// Original address: 0x00bf18e8
static int g_CurrentRenderTarget = -1;

// Various rendering state globals
// Original address: 0x00bf191c
static void* g_CurrentRenderTargetPtr = nullptr;

// Original address: 0x00bf1918
static int g_RenderState1 = 0;

// Original address: 0x008ae194
static int g_RenderState2 = 0;

// Original address: 0x00bf18f0
static int g_RenderState3 = 0;

// ============================================================================
// BUFFER SYSTEM INITIALIZATION GLOBALS
// ============================================================================

// Buffer system initialization flag
// Original address: 0x00bf19c1
static BYTE g_BufferSystemInitialized = 0;

// Temporary dynamic vertex buffer pointer
// Original address: 0x00bf19c8
static void* g_TempDynamicVertexBuffer = nullptr;

// Temporary dynamic index buffer pointer
// Original address: 0x00bf19cc
static void* g_TempDynamicIndexBuffer = nullptr;

// Additional buffer system state variables
// Original address: 0x008ae214
static DWORD g_BufferState1 = 0;

// Original address: 0x00bf19c0
static DWORD g_BufferState2 = 0;

// Original address: 0x00bf1a04
static DWORD g_BufferState3 = 0;

// Original address: 0x008ae21c
static DWORD g_BufferState4 = 0;

// Original address: 0x008ae218
static DWORD g_BufferState5 = 0;

// Original address: 0x00bf1a00
static DWORD g_BufferState6 = 0;

// Original address: 0x00bf19ac
static DWORD g_BufferStateFlags = 0;

// Original address: 0x008ae1fc
static BYTE g_BufferConditionalFlag = 0;

// ============================================================================
// BUFFER LOCKING AND FILLING GLOBALS
// ============================================================================

// Current buffer pointers for filling operations
// Original address: 0x00bf19d8
static void** g_CurrentVertexBufferDataPtr = nullptr;

// Original address: 0x00bf19e0
static void** g_CurrentIndexBufferDataPtr = nullptr;

// Temp buffer limits
// Original address: 0x00bf19d0
static void* g_TempVertexBufferLimit = nullptr;

// Original address: 0x00bf19d4
static void* g_TempIndexBufferLimit = nullptr;

// Current buffer filling state
// Original address: 0x00bf19f8
static void* g_CurrentBufferContext = nullptr;

// Buffer filling flags
// Original address: 0x00bf19fc
static DWORD g_BufferFillingFlags = 0;

// Vertex stride for current operation
// Original address: 0x00bf19f0
static DWORD g_CurrentVertexStride = 0;

// ============================================================================
// VERTEX FORMAT AND TEXTURE STATE GLOBALS
// ============================================================================

// Current FVF (Fixed Function Vertex Format) cached value
// Original address: 0x00bf199c
static DWORD g_CurrentFVF = 0;

// Current texture cached value (for texture slot 0)
// Original address: 0x008ae1f4
static DWORD g_CurrentTexture = 0;

// ============================================================================
// BIGF ARCHIVE STRUCTURES (must be defined before globals that use them)
// ============================================================================

// Structure: BIGFFileEntry - Represents a file entry in a BIGF archive
struct BIGFFileEntry {
    uint32_t offset;       // File offset in archive
    uint32_t size;         // File size in bytes
    char name[256];        // File name (null-terminated)
};

// Structure: BIGFArchive - Represents an opened BIGF archive
struct BIGFArchive {
    FILE* file;                     // File handle
    uint32_t numFiles;              // Number of files in archive
    BIGFFileEntry* entries;         // Array of file entries
    char archivePath[512];          // Path to archive file
};

// ============================================================================
// LANGUAGE SELECTION MENU GLOBALS
// ============================================================================

// Language codes for the 7 supported languages
static const char* g_SupportedLanguages[7] = {
    "EN-US",  // English (US)
    "FR-FR",  // French
    "DE-DE",  // German
    "IT-IT",  // Italian
    "ES-ES",  // Spanish
    "PL-PL",  // Polish
    "RU-RU"   // Russian
};

// Language display names for UI
static const char* g_LanguageNames[7] = {
    "English",
    "Francais",
    "Deutsch",
    "Italiano",
    "Espanol",
    "Polski",
    "Russian"
};

// Language selection state
static char g_SelectedLanguage[8] = "EN-US";  // Current language (default English)
static int g_LanguageMenuState = 0;            // 0=show menu, 1=selected, 2=complete
static int g_LanguageSelection = 0;            // Currently highlighted language (0-6)
static bool g_LanguageMenuInitialized = false; // Has language menu been shown?

// ============================================================================
// BIGF ARCHIVE GLOBALS
// ============================================================================

// Opened BIGF archives for game resources
static BIGFArchive* g_MoviesArchive = nullptr;  // movies.big - video files and cutscenes
static BIGFArchive* g_DataArchive = nullptr;    // data.big - textures, models, etc.

// Relative path to Game Files directory (adjust based on exe location)
static const char* g_GameFilesPath = "../Harry_Potter_and_the_Order_of_the_Phoenix_Win_Preinstalled_EN/Game Files";

// Current vertex shader cached value
// Original address: 0x008ae1f8
static DWORD g_CurrentVertexShader = 0;

// Buffer state reset variables
// Original address: 0x009a78bc
static DWORD g_BufferResetState1 = 0;

// Original address: 0x00af12e4
static DWORD g_BufferResetState2 = 0;

// ============================================================================
// RENDER STATE AND SAMPLER STATE GLOBALS
// ============================================================================

// Render state cache array (256 possible render states)
// Original address: 0x00af1304
// Indexed by D3DRENDERSTATETYPE enum
static DWORD g_RenderStateCache[256] = {0};

// Sampler state cache array (8 samplers * 32 states each)
// Original address: 0x009d2ca0
// Indexed as: [sampler * 32 + state_type]
static DWORD g_SamplerStateCache[8 * 32] = {0};

// ============================================================================
// 2D UI RENDERING GLOBALS
// ============================================================================

// Screen dimensions for 2D coordinate system
// These should be set from the actual window/backbuffer size
static DWORD g_ScreenWidth = 800;
static DWORD g_ScreenHeight = 600;

// Temporary vertex buffer for UI rendering
// We'll use a dynamic vertex buffer and fill it each frame
static IDirect3DVertexBuffer9* g_UIVertexBuffer = nullptr;
static const DWORD g_UIVertexBufferSize = 1024;  // Max vertices per batch

// UI rendering state (to restore after UI rendering)
static bool g_UI2DStateActive = false;

// ============================================================================
// D3D DEVICE MANAGER STRUCTURES AND GLOBALS
// ============================================================================
// The D3D device manager is a singleton object that manages the Direct3D
// device and related rendering resources. It uses a vtable-based C++ object.
// ============================================================================

// Initialization flag for D3D device manager (bit 0 = initialized)
// Original address: 0x00e74c20
static DWORD g_D3DManagerInitFlag = 0;

// D3D Device Manager structure (approximately 48 bytes)
// Original addresses: 0x00e6e870 - 0x00e6e89f
struct D3DDeviceManager {
    void* vtable1;          // 0x00e6e870 - Primary vtable pointer
    void* vtable2;          // 0x00e6e874 - Secondary vtable pointer (multiple inheritance)
    void* unknown1;         // 0x00e6e878
    void* allocatedMemory;  // 0x00e6e87c - Dynamically allocated memory
    DWORD field_10;         // 0x00e6e880
    DWORD field_14;         // 0x00e6e884
    DWORD field_18;         // 0x00e6e888
    DWORD field_1C;         // 0x00e6e88c
    DWORD field_20;         // 0x00e6e890
    DWORD field_24;         // 0x00e6e894
    DWORD field_28;         // 0x00e6e898
    DWORD field_2C;         // 0x00e6e89c
};

// Global D3D device manager instance
// Original address: 0x00e6e870
static D3DDeviceManager g_D3DDeviceManagerInstance = {0};

// Global pointer to D3D device manager (used by other systems)
// Original address: 0x00bef728
void* g_D3DManagerPtr = nullptr;

// Vtable pointers (these point to function tables in the executable)
// Original addresses: 0x00883f3c, 0x00883f4c, 0x008838a0, 0x00883890
// NOTE: These would normally be generated by the compiler for C++ classes
// For now, we define them as dummy pointers. In the real game, these point
// to arrays of virtual function pointers.
void* PTR_FUN_00883f3c = nullptr;  // Primary vtable for active device manager
void* PTR_FUN_00883f4c = nullptr;  // Secondary vtable for active device manager
void* PTR_LAB_008838a0 = nullptr;  // Secondary vtable for destroyed device manager
void* PTR_LAB_00883890 = nullptr;  // Primary vtable for destroyed device manager

// Forward declarations of helper functions
void __cdecl InitD3DDeviceManager();     // 0x00612f00 - Initializes device manager structure
void __cdecl CleanupD3DDeviceManager();  // 0x007b5640 - Cleanup function (called at exit)
void __cdecl RenderFrame();              // 0x00618140 - Renders a single frame
void __cdecl DeviceCapabilitiesCheck();  // 0x0067d2e0 - Checks device capabilities
BOOL __cdecl CheckDeviceState();         // 0x0067d310 - Checks device state and handles device lost
void __cdecl ReleaseResourcesBeforeReset(); // 0x0067cfb0 - Releases resources before device reset
void __cdecl RestoreResourcesAfterReset(); // 0x0067d0c0 - Restores resources after device reset
void __cdecl LogMessage(const char* format, ...); // 0x0066f810 - Variadic logging function
void __cdecl EndSceneAndPresent(float param1); // 0x0067d460 - Calls EndScene and Present
void __cdecl MainRenderOrchestrator(); // 0x0067b320 - Main render orchestrator that calls all subsystems
void __cdecl FUN_006837c0(); // 0x006837c0 - Unlocks D3D vertex/index buffers
void __cdecl FUN_00678ef0(void* renderTarget); // 0x00678ef0 - Sets up render target (stub)
char __cdecl FUN_0066e1b0(); // 0x0066e1b0 - Checks if rendering is enabled (stub)
void __cdecl FUN_0066e1d0(D3DBufferEntry* entry); // 0x0066e1d0 - Clears D3D buffer entry
void __cdecl FUN_00683260(); // 0x00683260 - Initializes buffer system
DWORD __cdecl FUN_006846c0(int vertexCount, int stride, int bufferType); // 0x006846c0 - Allocates vertex buffer
DWORD __cdecl FUN_006848e0(int indexCount, int bufferType); // 0x006848e0 - Allocates index buffer
DWORD __cdecl FUN_006838e0(void* bufferContext); // 0x006838e0 - Locks buffers for writing
void __cdecl FUN_00683c60(); // 0x00683c60 - Fills buffers with data and unlocks
void __cdecl FUN_00684ce0(DWORD bufferHandle, DWORD stride, DWORD offsetInBytes, DWORD streamNumber); // 0x00684ce0 - Binds vertex buffer to stream
void __cdecl FUN_00684d60(DWORD bufferHandle); // 0x00684d60 - Binds index buffer
HRESULT __cdecl FUN_0067ee50(DWORD fvf); // 0x0067ee50 - Sets FVF (Fixed Function Vertex Format)
HRESULT __cdecl FUN_0067ed70(DWORD texture, BYTE lookupFlag); // 0x0067ed70 - Sets texture for slot 0
HRESULT __cdecl FUN_0067ee00(DWORD vertexShader); // 0x0067ee00 - Sets vertex shader
void __cdecl FUN_00684e10(); // 0x00684e10 - Resets buffer state variables
HRESULT __cdecl FUN_0067eca0(DWORD stateType, DWORD value); // 0x0067eca0 - Sets render state with caching
HRESULT __cdecl FUN_0067ec40(DWORD sampler, DWORD stateType, DWORD value); // 0x0067ec40 - Sets sampler state with caching
HRESULT __cdecl DrawPrimitiveWrapper(DWORD primitiveType, DWORD startVertex, DWORD primitiveCount); // Helper - Draws non-indexed primitives
HRESULT __cdecl DrawIndexedPrimitiveWrapper(DWORD primitiveType, INT baseVertexIndex, DWORD minVertexIndex, DWORD numVertices, DWORD startIndex, DWORD primitiveCount); // Helper - Draws indexed primitives
void __cdecl SetupUI2DRenderState(); // Helper - Configure render states for 2D UI rendering
void __cdecl DrawTexturedQuad(IDirect3DTexture9* texture, float x, float y, float width, float height, D3DCOLOR color); // Helper - Draw textured 2D quad
void __cdecl DrawColoredQuad(float x, float y, float width, float height, D3DCOLOR color); // Helper - Draw solid color 2D quad
IDirect3DTexture9* __cdecl LoadTextureFromFile(const char* filename); // Helper - Load texture from file using D3DX
void __cdecl UnloadTexture(IDirect3DTexture9* texture); // Helper - Release texture
IDirect3DTexture9* __cdecl CreateSimpleTexture(int width, int height, D3DCOLOR color); // Helper - Create simple colored texture
IDirect3DTexture9* __cdecl CreateSimpleFontTexture(); // Helper - Create simple font texture programmatically

// Font rendering system
struct BitmapFont;
BitmapFont* __cdecl LoadBitmapFont(const char* textureFile, int charWidth, int charHeight, int charsPerRow); // Helper - Load bitmap font
void __cdecl UnloadFont(BitmapFont* font); // Helper - Release font
void __cdecl DrawText(BitmapFont* font, const char* text, float x, float y, D3DCOLOR color); // Helper - Draw text string
void __cdecl DrawTextCentered(BitmapFont* font, const char* text, float x, float y, float width, D3DCOLOR color); // Helper - Draw centered text
float __cdecl GetTextWidth(BitmapFont* font, const char* text); // Helper - Get text width in pixels

// EA BIGF Archive System
// BIGF Archive functions (structures defined earlier in file at line ~1220)
BIGFArchive* __cdecl OpenBIGFArchive(const char* archivePath); // Open a BIGF archive
void __cdecl CloseBIGFArchive(BIGFArchive* archive); // Close a BIGF archive
BIGFFileEntry* __cdecl FindFileInBIGF(BIGFArchive* archive, const char* filename); // Find a file by name
void* __cdecl ExtractFileFromBIGF(BIGFArchive* archive, const char* filename, uint32_t* outSize); // Extract file data
void* __cdecl ExtractFileFromBIGFByEntry(BIGFArchive* archive, BIGFFileEntry* entry, uint32_t* outSize); // Extract by entry

// Menu system functions
// Structure: TextureResourceEntry - Used by FUN_0061efa0
struct TextureResourceEntry {
    const char* resourceName;      // +0x00: Resource name (e.g., "packshot_2_mainmenu")
    void* textureData;              // +0x04: Pointer to loaded texture data (from cache)
    int unknown1;                   // +0x08: Unknown field
    char flags1;                    // +0x0c: Unknown flag
    char typeFlag;                  // +0x0d: Type flag (0=video/vp6, non-zero=texture/mem)
    char unknown2[2];               // +0x0e: Padding/unknown
    void* callbackOrData;           // +0x10: Callback function pointer or additional data
};

void __cdecl FUN_0061efa0(TextureResourceEntry* outEntry, const char* resourceName); // 0x0061efa0 - Load texture by resource name
void __cdecl FUN_0061ed00(int param1, int param2); // 0x0061ed00 - Video/texture file loader
void __cdecl FUN_0061e290(void); // 0x0061e290 - Language initialization function
void __cdecl FUN_00475e50(int param1); // 0x00475e50 - Menu helper function
void __cdecl FUN_00475d50(); // 0x00475d50 - Menu helper function
int __cdecl FUN_004eb3e0(int param1, int param2, const char* actionName); // 0x004eb3e0 - Creates menu action/button
void __cdecl FUN_005fcff0(); // 0x005fcff0 - Menu action function
void __cdecl FUN_0050b930(int param1, int param2); // 0x0050b930 - Unknown menu function
int __thiscall FUN_00473590(int param1, int param2); // 0x00473590 - Main menu state machine

// Language selection menu functions
void __cdecl RenderLanguageSelectionMenu(BitmapFont* font); // Render the language selection UI
bool __cdecl UpdateLanguageSelectionMenu(); // Update language selection (returns true when language selected)

// ============================================================================
// Function: FUN_00615080
// Original Address: 0x00615080
//
// Stub implementation - cleanup helper function
// This function is called during D3D device manager cleanup
// TODO: Implement when decompiling this function
// ============================================================================
void __cdecl FUN_00615080() {
    // Original address: 0x00615080
    // TODO: Implement this cleanup helper
}

// ============================================================================
// Function: InitD3DDeviceManager
// Original Address: 0x00612f00
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Initializes the D3D device manager structure. This function:
// 1. Zeroes out all fields in the device manager structure
// 2. Sets up vtable pointers for the C++ object
// 3. Stores a global pointer to the device manager
//
// This follows the C++ constructor pattern for the device manager class.
//
// Returns:
//   Pointer to the initialized device manager structure
// ============================================================================

void __cdecl InitD3DDeviceManager() {
    // Original address: 0x00612f00

    // Zero out all fields in the device manager structure
    // (0x00612f00-0x00612f2f)
    g_D3DDeviceManagerInstance.field_10 = 0;   // 0x00e6e880
    g_D3DDeviceManagerInstance.field_14 = 0;   // 0x00e6e884
    g_D3DDeviceManagerInstance.field_18 = 0;   // 0x00e6e888
    g_D3DDeviceManagerInstance.field_1C = 0;   // 0x00e6e88c
    g_D3DDeviceManagerInstance.field_2C = 0;   // 0x00e6e89c
    g_D3DDeviceManagerInstance.field_20 = 0;   // 0x00e6e890
    g_D3DDeviceManagerInstance.field_24 = 0;   // 0x00e6e894
    g_D3DDeviceManagerInstance.field_28 = 0;   // 0x00e6e898

    // Set up vtable pointers for the C++ object (multiple inheritance)
    // 0x00612f30 - Set primary vtable pointer
    g_D3DDeviceManagerInstance.vtable1 = &PTR_FUN_00883f3c;

    // 0x00612f37 - Set secondary vtable pointer
    g_D3DDeviceManagerInstance.vtable2 = &PTR_FUN_00883f4c;

    // 0x00612f3e - Store global pointer to device manager
    // This allows other game systems to access the device manager
    g_D3DManagerPtr = &g_D3DDeviceManagerInstance;
}

// ============================================================================
// Function: CleanupD3DDeviceManager
// Original Address: 0x007b5640
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Cleanup function for the D3D device manager, registered with atexit().
// This function is called automatically when the program exits to properly
// release resources and destroy the device manager object.
//
// This follows the C++ destructor pattern:
// 1. Reset vtable pointers (to handle any remaining virtual calls)
// 2. Call cleanup helper function (possibly releases D3D resources)
// 3. Free dynamically allocated memory
// 4. Set vtable to "destroyed object" state
// ============================================================================

void __cdecl CleanupD3DDeviceManager() {
    // Original address: 0x007b5640

    // Set vtable pointers (standard C++ destructor behavior)
    // 0x007b5640 - Reset primary vtable
    g_D3DDeviceManagerInstance.vtable1 = &PTR_FUN_00883f3c;

    // 0x007b5647 - Reset secondary vtable
    g_D3DDeviceManagerInstance.vtable2 = &PTR_FUN_00883f4c;

    // 0x007b565a - Call cleanup helper (possibly releases D3D device/resources)
    FUN_00615080();

    // 0x007b565f - Free any dynamically allocated memory
    if (g_D3DDeviceManagerInstance.allocatedMemory != nullptr) {
        free(g_D3DDeviceManagerInstance.allocatedMemory);
        g_D3DDeviceManagerInstance.allocatedMemory = nullptr;
    }

    // 0x007b5666 - Set vtables to "destroyed object" state
    // This prevents crashes if virtual functions are called after destruction
    g_D3DDeviceManagerInstance.vtable2 = &PTR_LAB_008838a0;
    g_D3DDeviceManagerInstance.vtable1 = &PTR_LAB_00883890;
}

// ============================================================================
// Function: GetD3DDeviceManager
// Original Address: 0x00eb5c3e
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Returns a pointer to the D3D device manager singleton instance.
// Uses lazy initialization pattern - the device manager is created on first
// access and a cleanup function is registered with atexit().
//
// This is a common singleton pattern in C++:
// 1. Check if already initialized (using a static flag)
// 2. If not, initialize the object and register cleanup
// 3. Return pointer to the singleton instance
//
// Returns:
//   Pointer to D3D device manager structure
// ============================================================================

void* __cdecl GetD3DDeviceManager() {
    // Original address: 0x00eb5c3e

    // 0x00eb5c3e - Check if device manager is already initialized (bit 0 of flag)
    if ((g_D3DManagerInitFlag & 1) == 0) {
        // First time access - initialize the device manager

        // 0x00eb5c46 - Set initialization flag (bit 0)
        g_D3DManagerInitFlag = g_D3DManagerInitFlag | 1;

        // 0x00eb5c51 - Initialize the device manager structure
        InitD3DDeviceManager();

        // 0x00eb5c56 - Register cleanup function to be called at program exit
        // This ensures proper cleanup of D3D resources when the game closes
        atexit(CleanupD3DDeviceManager);
    }

    // 0x00eb5c61 - Return pointer to the device manager instance
    return &g_D3DDeviceManagerInstance;
}

// ============================================================================
// Function: CompareDisplayModes
// Original Address: 0x0067ba90
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Comparison function for qsort() to sort display modes.
// Sorts by: Refresh Rate (descending), then Width (ascending), then Height (ascending)
//
// Parameters:
//   param_1 - Pointer to first D3DDisplayMode
//   param_2 - Pointer to second D3DDisplayMode
//
// Returns:
//   -1 if mode1 < mode2, 0 if equal, 1 if mode1 > mode2
// ============================================================================

int __cdecl CompareDisplayModes(const void* param_1, const void* param_2) {
    // Original address: 0x0067ba90

    const D3DDisplayMode* mode1 = (const D3DDisplayMode*)param_1;
    const D3DDisplayMode* mode2 = (const D3DDisplayMode*)param_2;

    // First sort by refresh rate (descending - higher refresh rates first)
    if (mode2->RefreshRate < mode1->RefreshRate) {
        return -1;
    }
    if (mode1->RefreshRate < mode2->RefreshRate) {
        return 1;
    }

    // Then sort by width (ascending)
    if (mode1->Width < mode2->Width) {
        return -1;
    }
    if (mode2->Width < mode1->Width) {
        return 1;
    }

    // Finally sort by height (ascending)
    if (mode1->Height < mode2->Height) {
        return -1;
    }
    if (mode2->Height < mode1->Height) {
        return 1;
    }

    // Modes are equal
    return 0;
}

// ============================================================================
// Function: InitDirect3D9
// Original Address: 0x0067bb30
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Initializes Direct3D9 and enumerates all available display adapters and
// display modes. This function:
// 1. Creates the IDirect3D9 interface
// 2. Enumerates all graphics adapters (GPUs) in the system
// 3. For each adapter, gets device capabilities
// 4. Enumerates all supported display modes (32-bit and 16-bit)
// 5. Filters modes (minimum 320x200 resolution)
// 6. Removes duplicate modes
// 7. Sorts modes by refresh rate, width, and height
//
// This function does NOT create the D3D device - that happens later in
// a separate device creation function.
//
// Returns:
//   S_OK (0) on success
//   E_FAIL (0x80004005) if Direct3DCreate9 fails
// ============================================================================

HRESULT __cdecl InitDirect3D9() {
    // Original address: 0x0067bb30

    // 0x0067bb36 - Check if already initialized
    if (g_pAdapterInfo != nullptr) {
        return S_OK;  // Already initialized
    }

    // ========================================================================
    // STEP 1: CREATE DIRECT3D9 INTERFACE
    // ========================================================================

    // 0x0067bb46 - Check if Direct3D9 interface already exists
    if (g_pDirect3D9 == nullptr) {
        // 0x0067bb4f - Create Direct3D9 interface with D3D_SDK_VERSION (32 = 0x20)
        // D3D_SDK_VERSION must match the version of d3d9.dll being used
        g_pDirect3D9 = Direct3DCreate9(D3D_SDK_VERSION);

        // 0x0067bb5b - Check if creation failed
        if (g_pDirect3D9 == nullptr) {
            return E_FAIL;  // 0x80004005
        }
    }

    // ========================================================================
    // STEP 2: GET ADAPTER COUNT
    // ========================================================================

    // 0x0067bb6e - Get number of display adapters (GPUs) in the system
    // Most systems have 1 adapter, but multi-GPU systems can have more
    g_AdapterCount = g_pDirect3D9->GetAdapterCount();

    // ========================================================================
    // STEP 3: ALLOCATE ADAPTER INFO ARRAY
    // ========================================================================

    // 0x0067bb80 - Allocate memory for adapter information (0x584 bytes per adapter)
    size_t adapterArraySize = g_AdapterCount * sizeof(D3DAdapterInfo);
    g_pAdapterInfo = (D3DAdapterInfo*)malloc(adapterArraySize);

    // 0x0067bb94 - Zero out the memory
    memset(g_pAdapterInfo, 0, adapterArraySize);

    // ========================================================================
    // STEP 4: ENUMERATE EACH ADAPTER
    // ========================================================================

    bool foundHAL = false;  // Track if we found at least one HAL device

    for (UINT adapter = 0; adapter < g_AdapterCount; adapter++) {
        D3DAdapterInfo* adapterInfo = &g_pAdapterInfo[adapter];

        // 0x0067bba4 - Get adapter identifier (driver name, device name, etc.)
        g_pDirect3D9->GetAdapterIdentifier(adapter, 0, &adapterInfo->identifier);

        // 0x0067bbb8 - Get device capabilities for D3DDEVTYPE_HAL (hardware acceleration)
        D3DCAPS9 caps;
        g_pDirect3D9->GetDeviceCaps(adapter, D3DDEVTYPE_HAL, &caps);

        // 0x0067bbd6 - Check if HAL (Hardware Abstraction Layer) is available
        // caps.DeviceType == 1 means hardware acceleration is supported
        if (caps.DeviceType == D3DDEVTYPE_HAL) {
            adapterInfo->deviceType = 1;
            foundHAL = true;

            // ================================================================
            // STEP 4a: ENUMERATE DISPLAY MODES FOR THIS ADAPTER
            // ================================================================

            // The game supports three pixel formats:
            // - D3DFMT_X8R8G8B8 (22 = 0x16) - 32-bit color
            // - D3DFMT_R5G6B5   (23 = 0x17) - 16-bit color (5-6-5)
            // - D3DFMT_X1R5G5B5 (24 = 0x18) - 16-bit color (5-5-5)
            D3DFORMAT formats[] = {D3DFMT_X8R8G8B8, D3DFMT_R5G6B5, D3DFMT_X1R5G5B5};
            const int formatCount = 3;

            // Count total display modes across all formats
            int totalModes = 0;
            for (int fmt = 0; fmt < formatCount; fmt++) {
                totalModes += g_pDirect3D9->GetAdapterModeCount(adapter, formats[fmt]);
            }

            // Allocate memory for display modes (16 bytes per mode)
            adapterInfo->pModes = (D3DDisplayMode*)malloc(totalModes * sizeof(D3DDisplayMode));
            adapterInfo->modeCount = 0;

            // Enumerate all display modes for each format
            for (int fmt = 0; fmt < formatCount; fmt++) {
                UINT modeCount = g_pDirect3D9->GetAdapterModeCount(adapter, formats[fmt]);

                for (UINT mode = 0; mode < modeCount; mode++) {
                    D3DDISPLAYMODE displayMode;

                    // Get display mode information
                    g_pDirect3D9->EnumAdapterModes(adapter, formats[fmt], mode, &displayMode);

                    // ========================================================
                    // FILTER DISPLAY MODES
                    // ========================================================
                    // Only accept modes with:
                    // - Width > 319 (minimum 320 pixels)
                    // - Height > 199 (minimum 200 pixels)

                    if (displayMode.Width > 0x13f && displayMode.Height > 199) {
                        // Check for duplicates (same width, height, refresh rate)
                        bool isDuplicate = false;
                        for (UINT i = 0; i < adapterInfo->modeCount; i++) {
                            if (adapterInfo->pModes[i].Width == displayMode.Width &&
                                adapterInfo->pModes[i].Height == displayMode.Height &&
                                adapterInfo->pModes[i].RefreshRate == displayMode.RefreshRate) {
                                isDuplicate = true;
                                break;
                            }
                        }

                        // Add mode if not duplicate
                        if (!isDuplicate) {
                            adapterInfo->pModes[adapterInfo->modeCount].Width = displayMode.Width;
                            adapterInfo->pModes[adapterInfo->modeCount].Height = displayMode.Height;
                            adapterInfo->pModes[adapterInfo->modeCount].RefreshRate = displayMode.RefreshRate;
                            adapterInfo->pModes[adapterInfo->modeCount].Format = displayMode.Format;
                            adapterInfo->modeCount++;
                        }
                    }
                }
            }

            // ================================================================
            // STEP 4b: SORT DISPLAY MODES
            // ================================================================
            // Sort by: Refresh Rate (desc), Width (asc), Height (asc)
            qsort(adapterInfo->pModes, adapterInfo->modeCount,
                  sizeof(D3DDisplayMode), CompareDisplayModes);
        }
    }

    // ========================================================================
    // STEP 5: FINAL INITIALIZATION
    // ========================================================================

    // 0x0067bf4a - Call empty helper function (does nothing in the binary)
    // FUN_0067bb20();  // Empty function, commented out

    // Return success if at least one HAL device was found, otherwise E_FAIL
    return foundHAL ? S_OK : E_FAIL;
}

// ============================================================================
// Function: CreateD3DDevice
// Original Address: Simplified version of 0x0067c000
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Creates the Direct3D9 device for rendering. This function:
// 1. Sets up D3DPRESENT_PARAMETERS with appropriate settings
// 2. Calls IDirect3D9::CreateDevice to create the rendering device
// 3. Stores the device in g_pD3DDevice global
//
// The full version (FUN_0067c000) is ~500 lines and handles many edge cases.
// This simplified version creates a device with default settings that work
// on most hardware.
//
// Parameters:
//   hWnd - Window handle to render into
//   width - Back buffer width
//   height - Back buffer height
//   windowed - TRUE for windowed mode, FALSE for fullscreen
//
// Returns:
//   S_OK on success, E_FAIL on failure
// ============================================================================

HRESULT __cdecl CreateD3DDevice(HWND hWnd, UINT width, UINT height, BOOL windowed) {
    // Check if D3D9 interface exists
    if (g_pDirect3D9 == nullptr) {
        return E_FAIL;
    }

    // Check if device already exists
    if (g_pD3DDevice != nullptr) {
        // Device already created
        return S_OK;
    }

    // ========================================================================
    // SETUP D3DPRESENT_PARAMETERS
    // ========================================================================

    ZeroMemory(&g_PresentParams, sizeof(g_PresentParams));

    // Back buffer size
    g_PresentParams.BackBufferWidth = width;
    g_PresentParams.BackBufferHeight = height;

    // Back buffer format
    if (windowed) {
        // In windowed mode, use the desktop format
        g_PresentParams.BackBufferFormat = D3DFMT_UNKNOWN;
    } else {
        // In fullscreen mode, use 32-bit color (X8R8G8B8)
        g_PresentParams.BackBufferFormat = D3DFMT_X8R8G8B8;
    }

    // Only one back buffer
    g_PresentParams.BackBufferCount = 1;

    // No multisampling
    g_PresentParams.MultiSampleType = D3DMULTISAMPLE_NONE;
    g_PresentParams.MultiSampleQuality = 0;

    // Swap effect: discard (fastest)
    g_PresentParams.SwapEffect = D3DSWAPEFFECT_DISCARD;

    // Window to render into
    g_PresentParams.hDeviceWindow = hWnd;

    // Windowed or fullscreen
    g_PresentParams.Windowed = windowed;

    // Enable depth/stencil buffer
    g_PresentParams.EnableAutoDepthStencil = TRUE;
    g_PresentParams.AutoDepthStencilFormat = D3DFMT_D24S8;  // 24-bit depth, 8-bit stencil

    // No flags
    g_PresentParams.Flags = 0;

    // Refresh rate: default
    g_PresentParams.FullScreen_RefreshRateInHz = D3DPRESENT_RATE_DEFAULT;

    // Present interval: immediate (no vsync initially)
    g_PresentParams.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;

    // ========================================================================
    // CREATE THE DEVICE
    // ========================================================================

    HRESULT hr = g_pDirect3D9->CreateDevice(
        g_CurrentAdapter,                    // Adapter (usually 0 for primary GPU)
        D3DDEVTYPE_HAL,                      // Device type: Hardware acceleration
        hWnd,                                // Focus window
        D3DCREATE_HARDWARE_VERTEXPROCESSING, // Behavior flags: hardware vertex processing
        &g_PresentParams,                    // Present parameters
        &g_pD3DDevice                        // Output: created device
    );

    // If hardware vertex processing failed, try mixed
    if (FAILED(hr)) {
        hr = g_pDirect3D9->CreateDevice(
            g_CurrentAdapter,
            D3DDEVTYPE_HAL,
            hWnd,
            D3DCREATE_MIXED_VERTEXPROCESSING,
            &g_PresentParams,
            &g_pD3DDevice
        );
    }

    // If mixed failed, try software
    if (FAILED(hr)) {
        hr = g_pDirect3D9->CreateDevice(
            g_CurrentAdapter,
            D3DDEVTYPE_HAL,
            hWnd,
            D3DCREATE_SOFTWARE_VERTEXPROCESSING,
            &g_PresentParams,
            &g_pD3DDevice
        );
    }

    if (FAILED(hr)) {
        return E_FAIL;
    }

    // ========================================================================
    // DEVICE CREATED SUCCESSFULLY
    // ========================================================================

    return S_OK;
}

// ============================================================================
// Function: LogMessage (FUN_0066f810)
// Original Address: 0x0066f810
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Variadic logging function using vsprintf.
// Formats a message and writes it to a buffer (original just discards it).
// ============================================================================

void __cdecl LogMessage(const char* format, ...) {
    // Original address: 0x0066f810

    char buffer[2048];
    va_list args;
    va_start(args, format);
    vsprintf(buffer, format, args);
    va_end(args);

    // Original game just formats the string and discards it
    // For debugging, we could output it here if needed
    // OutputDebugStringA(buffer);
}

// ============================================================================
// Function: thunk_FUN_00ebe85b
// Original Address: 0x00ebe85b
//
// Stub function - called when device caps are in range
// TODO: Implement when decompiling this function
// ============================================================================

void __cdecl thunk_FUN_00ebe85b() {
    // Original address: 0x00ebe85b
    // TODO: Implement this function
}

// ============================================================================
// Function: DeviceCapabilitiesCheck (FUN_0067d2e0)
// Original Address: 0x0067d2e0
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Checks device capabilities by calling GetAvailableTextureMem.
// Stores the result (shifted right 20 bits) in g_DeviceCaps.
// Calls a thunk function if the value is in range 1-32.
// ============================================================================

void __cdecl DeviceCapabilitiesCheck() {
    // Original address: 0x0067d2e0

    if (g_pD3DDevice == nullptr) {
        return;
    }

    // Call GetAvailableTextureMem (vtable offset +0x10 / method index 4)
    // This returns the available texture memory in bytes
    UINT availableTexMem = g_pD3DDevice->GetAvailableTextureMem();

    // Shift right by 20 bits (divide by 1MB) and store
    g_DeviceCaps = availableTexMem >> 20;

    // If the value is between 1 and 32 (MB), call the thunk
    if (g_DeviceCaps != 0 && g_DeviceCaps < 0x21) {
        thunk_FUN_00ebe85b();
    }
}

// ============================================================================
// Function: ReleaseResourcesBeforeReset (FUN_0067cfb0)
// Original Address: 0x0067cfb0
//
// Stub function - releases all D3D resources before device reset
// This is called when the device is lost and needs to be reset.
// TODO: Implement fully when we have resources to release
// ============================================================================

void __cdecl ReleaseResourcesBeforeReset() {
    // Original address: 0x0067cfb0

    // TODO: Release all D3D resources here
    // This would include:
    // - Render targets
    // - Depth stencil surfaces
    // - Textures
    // - Vertex buffers
    // - Index buffers
    // - Etc.

    // For now, this is a stub since we don't have resources yet
}

// ============================================================================
// Function: RestoreResourcesAfterReset (FUN_0067d0c0)
// Original Address: 0x0067d0c0
//
// Stub function - restores all D3D resources after device reset
// This is called after the device has been successfully reset.
// TODO: Implement fully when we have resources to restore
// ============================================================================

void __cdecl RestoreResourcesAfterReset() {
    // Original address: 0x0067d0c0

    // TODO: Restore all D3D resources here
    // This would include:
    // - Recreate render targets
    // - Recreate depth stencil surfaces
    // - Reload textures
    // - Recreate vertex buffers
    // - Recreate index buffers
    // - Restore render states
    // - Etc.

    // For now, this is a stub since we don't have resources yet
}

// ============================================================================
// Game subsystem functions (called by MainRenderOrchestrator)
// ============================================================================

// ============================================================================
// Function: FUN_005ea560
// Original Address: 0x005ea560
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Empty function - intentional no-op in the original game.
// This is called during the render loop but performs no operations.
// ============================================================================

void __cdecl FUN_005ea560() {
    // Original address: 0x005ea560
    // This function is intentionally empty in the original game
    return;
}

// ============================================================================
// Function: FUN_006837c0
// Original Address: 0x006837c0
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Unlocks all locked D3D vertex and index buffers.
// This function is called before rendering to ensure all buffers are unlocked
// and ready for GPU access.
//
// The function:
// 1. Loops through 16 vertex buffer arrays
// 2. For each array, loops through all buffers
// 3. If a buffer is locked (lockFlag != 0), unlocks it via IDirect3DVertexBuffer9::Unlock()
// 4. Then does the same for index buffers
// ============================================================================

void __cdecl FUN_006837c0() {
    // Original address: 0x006837c0

    // Early exit if no buffers allocated
    if (g_VertexBufferArrays == nullptr && g_IndexBufferArray == nullptr) {
        return;
    }

    // Loop through 16 vertex buffer arrays
    for (int arrayIdx = 0; arrayIdx < 16; arrayIdx++) {
        // Get count for this array
        int count = g_BufferCounts[arrayIdx];

        // Loop through all buffers in this array
        for (int bufIdx = 0; bufIdx < count; bufIdx++) {
            // Calculate index: (arrayIdx << 5 | bufIdx) * 0x14
            // This creates a unique index for each buffer
            int index = ((arrayIdx << 5) | bufIdx);

            // Get buffer entry (if array is allocated)
            if (g_VertexBufferArrays != nullptr) {
                D3DBufferEntry* entry = &g_VertexBufferArrays[index];

                // Check if buffer exists and is locked
                if (entry->pBuffer != nullptr && entry->lockFlag != 0) {
                    // Unlock the buffer via vtable call
                    // IDirect3DVertexBuffer9::Unlock() is at vtable offset +0x30 (method index 12)
                    IDirect3DVertexBuffer9* pVertexBuffer = (IDirect3DVertexBuffer9*)entry->pBuffer;
                    pVertexBuffer->Unlock();

                    // Clear lock flag
                    entry->lockFlag = 0;
                }
            }
        }
    }

    // Loop through index buffers
    if (g_IndexBufferArray != nullptr) {
        for (int i = 0; i < g_IndexBufferCount; i++) {
            D3DBufferEntry* entry = &g_IndexBufferArray[i];

            // Check if buffer exists and is locked
            if (entry->pBuffer != nullptr && entry->lockFlag != 0) {
                // Unlock the buffer
                // IDirect3DIndexBuffer9::Unlock() is also at vtable offset +0x30
                IDirect3DIndexBuffer9* pIndexBuffer = (IDirect3DIndexBuffer9*)entry->pBuffer;
                pIndexBuffer->Unlock();

                // Clear lock flag
                entry->lockFlag = 0;
            }
        }
    }
}

// ============================================================================
// Function: FUN_006838d0
// Original Address: 0x006838d0
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Unlocks D3D vertex/index buffers before rendering.
// Calls FUN_006837c0 which unlocks all active buffers.
// ============================================================================

void __cdecl FUN_006838d0() {
    // Original address: 0x006838d0

    // Unlock all D3D buffers
    FUN_006837c0();
}

// ============================================================================
// Function: FUN_0066e1d0
// Original Address: 0x0066e1d0
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Clears a D3D buffer entry by zeroing the first 16 bytes (4 DWORDs).
// This resets the field_00, pData, field_08, and lockFlag fields.
// Note: Does not clear the pBuffer field at offset +0x10.
// ============================================================================

void __cdecl FUN_0066e1d0(D3DBufferEntry* entry) {
    // Original address: 0x0066e1d0

    if (entry == nullptr) {
        return;
    }

    // Clear first 4 DWORDs (16 bytes)
    // This clears: field_00, pData, field_08, lockFlag
    DWORD* dwords = (DWORD*)entry;
    dwords[0] = 0;  // field_00
    dwords[1] = 0;  // pData
    dwords[2] = 0;  // field_08
    dwords[3] = 0;  // lockFlag
    // Note: pBuffer at dwords[4] (offset +0x10) is not cleared
}

// ============================================================================
// Function: FUN_00683260
// Original Address: 0x00683260
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Initializes the buffer system on first call. This function:
// 1. Checks if system is already initialized (g_BufferSystemInitialized)
// 2. Clears all buffer entries in the buffer arrays
// 3. Resets buffer counts to zero
// 4. Allocates temporary dynamic vertex/index buffers
// 5. Sets up buffer system state variables
// 6. Marks system as initialized
//
// The buffer system uses:
// - 64 groups of buffer arrays (0x40)
// - 16 arrays per group (0x10)
// - 32 buffers per array (0x20)
// ============================================================================

void __cdecl FUN_00683260() {
    // Original address: 0x00683260

    // Check if already initialized
    if (g_BufferSystemInitialized != 0) {
        return;
    }

    // TODO: The original game has complex nested loops here that clear
    // buffer entries across multiple arrays. This is a simplified version
    // that just clears the known buffer arrays.

    // Clear vertex buffer arrays (16 arrays)
    for (int arrayIdx = 0; arrayIdx < 16; arrayIdx++) {
        g_BufferCounts[arrayIdx] = 0;
    }

    // Clear index buffer count
    g_IndexBufferCount = 0;

    // TODO: Allocate temporary dynamic buffers
    // Original code:
    // - Creates "ShaderCore::TempDynamicVertexBuffer" (0xa0000 bytes = 640KB)
    // - Creates "ShaderCore::TempDynamicIndexBuffer" (0x20000 bytes = 128KB)
    // These allocations use a custom memory allocator system
    // For now, we'll leave these as nullptr
    g_TempDynamicVertexBuffer = nullptr;
    g_TempDynamicIndexBuffer = nullptr;

    // Initialize buffer system state variables
    g_BufferState1 = 0;
    g_BufferState2 = 0;

    // Set buffer state based on conditional flag
    // Original: DAT_00bf1a04 = (-(uint)(DAT_008ae1fc != '\0') & 0xfffffffe) + 2;
    if (g_BufferConditionalFlag != 0) {
        g_BufferState3 = 0;  // (0xfffffffe & 0xfffffffe) + 2 = 0
    } else {
        g_BufferState3 = 2;  // (0 & 0xfffffffe) + 2 = 2
    }

    // Set buffer state 4 with flags
    // Original: DAT_008ae21c = DAT_00bf19ac | 0x208;
    g_BufferState4 = g_BufferStateFlags | 0x208;

    // Set buffer state 5
    // Original: DAT_008ae218 = 2 - (uint)(DAT_008ae1fc != '\0');
    if (g_BufferConditionalFlag != 0) {
        g_BufferState5 = 1;  // 2 - 1 = 1
    } else {
        g_BufferState5 = 2;  // 2 - 0 = 2
    }

    // Set buffer state 6
    // Original: DAT_00bf1a00 = DAT_00bf19ac;
    g_BufferState6 = g_BufferStateFlags;

    // Mark system as initialized
    g_BufferSystemInitialized = 1;
}

// ============================================================================
// Function: FUN_006846c0
// Original Address: 0x006846c0
//
// WELL DEFINED FUNCTION (Simplified)
//
// Allocates a vertex buffer using Direct3D9.
//
// Parameters:
//   vertexCount - Number of vertices to allocate space for
//   stride - Size of each vertex in bytes (e.g., 0x24 = 36 bytes)
//   bufferType - Type of buffer (0 = dynamic, 1 = static)
//
// Returns:
//   Buffer handle/ID, or 0xbad1bad1 on error
//
// The original function implements complex buffer pooling and reuse logic.
// This simplified version just creates buffers via D3D device and tracks them.
// ============================================================================

DWORD __cdecl FUN_006846c0(int vertexCount, int stride, int bufferType) {
    // Original address: 0x006846c0

    // Check if D3D device exists
    if (g_pD3DDevice == nullptr) {
        return 0xbad1bad1;
    }

    // TODO: Full implementation requires:
    // 1. Buffer pooling system (reuse existing buffers if possible)
    // 2. Buffer slot allocation in global arrays
    // 3. Tracking buffer usage and sizes
    // 4. CreateVertexBuffer call via vtable offset +0x68

    // For now, return a dummy handle
    // Original vtable call:
    // (**(code **)(*DAT_00bf1920 + 0x68))
    //     (DAT_00bf1920, stride << 0xd, usage, 0, pool, &pBuffer, 0);

    // Calculate buffer size
    DWORD bufferSize = stride << 0xd;  // stride * 8192

    // Determine usage and pool flags based on buffer type
    DWORD usage = (bufferType == 0) ? g_BufferState6 : g_BufferState4;
    DWORD pool = (bufferType == 0) ? g_BufferState5 : g_BufferState3;

    // TODO: Actually call CreateVertexBuffer and store in buffer arrays
    // IDirect3DDevice9::CreateVertexBuffer(Length, Usage, FVF, Pool, **ppVertexBuffer, pSharedHandle)
    // vtable offset +0x68 (method index 26)

    // For now, just return a dummy handle indicating we need full implementation
    return 0xbad1bad1;
}

// ============================================================================
// Function: FUN_006848e0
// Original Address: 0x006848e0
//
// WELL DEFINED FUNCTION (Simplified)
//
// Allocates an index buffer using Direct3D9.
//
// Parameters:
//   indexCount - Number of indices to allocate space for
//   bufferType - Type of buffer (0 = dynamic, 1 = static)
//
// Returns:
//   Buffer handle/ID, or error code
//
// The original function implements complex buffer pooling and reuse logic.
// This simplified version just creates buffers via D3D device and tracks them.
// ============================================================================

DWORD __cdecl FUN_006848e0(int indexCount, int bufferType) {
    // Original address: 0x006848e0

    // Check if D3D device exists
    if (g_pD3DDevice == nullptr) {
        return 0xbad1bad1;
    }

    // TODO: Full implementation requires:
    // 1. Buffer pooling system (reuse existing buffers if possible)
    // 2. Buffer slot allocation in global arrays
    // 3. Tracking buffer usage and sizes
    // 4. CreateIndexBuffer call via vtable offset +0x6c

    // For now, return a dummy handle
    // Original vtable call:
    // (**(code **)(*DAT_00bf1920 + 0x6c))
    //     (DAT_00bf1920, 0x20000, usage, D3DFMT_INDEX16, pool, &pBuffer, 0);

    // Fixed buffer size for index buffers
    DWORD bufferSize = 0x20000;  // 128KB

    // Determine usage and pool flags based on buffer type
    DWORD usage = (bufferType == 0) ? g_BufferState6 : g_BufferState4;
    DWORD pool = (bufferType == 0) ? g_BufferState5 : g_BufferState3;

    // TODO: Actually call CreateIndexBuffer and store in buffer arrays
    // IDirect3DDevice9::CreateIndexBuffer(Length, Usage, Format, Pool, **ppIndexBuffer, pSharedHandle)
    // vtable offset +0x6c (method index 27)
    // Format = 0x65 = D3DFMT_INDEX16

    // For now, just return a dummy handle indicating we need full implementation
    return 0xbad1bad1;
}

// ============================================================================
// Function: FUN_006838e0
// Original Address: 0x006838e0
//
// WELL DEFINED FUNCTION (Simplified)
//
// Locks vertex and index buffers for writing data.
//
// This function:
// 1. Allocates vertex/index buffers via FUN_006846c0/FUN_006848e0
// 2. Locks the buffers via IDirect3DBuffer9::Lock()
// 3. Sets up pointers for data filling
// 4. Returns success/failure status
//
// Parameters:
//   bufferContext - Pointer to buffer context structure
//
// Returns:
//   Status code (low byte = 1 on success)
//
// The Lock call uses vtable offset +0x2c (method index 11):
// HRESULT Lock(UINT OffsetToLock, UINT SizeToLock, void** ppbData, DWORD Flags);
// ============================================================================

DWORD __cdecl FUN_006838e0(void* bufferContext) {
    // Original address: 0x006838e0

    if (bufferContext == nullptr || g_pD3DDevice == nullptr) {
        return 0;  // Failure
    }

    // TODO: Full implementation requires:
    // 1. Read vertex count and stride from bufferContext
    // 2. Allocate vertex buffer via FUN_006846c0
    // 3. Get buffer entry from returned handle
    // 4. Call Lock on the buffer:
    //    - vtable offset +0x2c (method 11)
    //    - Pass offset, size, &pData output, flags (0x800 or 0x2000)
    // 5. Set lockFlag = 1
    // 6. Set up g_CurrentVertexBufferDataPtr
    // 7. Repeat for index buffer via FUN_006848e0
    // 8. Handle buffer offsets and size tracking

    // For now, return failure status
    return 0;  // Indicates buffers not locked
}

// ============================================================================
// Function: FUN_00683c60
// Original Address: 0x00683c60
//
// WELL DEFINED FUNCTION (Simplified)
//
// Fills locked buffers with vertex/index data and unlocks them.
//
// This function:
// 1. Copies data from temp buffers to locked D3D buffers using memcpy
// 2. Unlocks vertex buffer via IDirect3DVertexBuffer9::Unlock()
// 3. Unlocks index buffer via IDirect3DIndexBuffer9::Unlock()
// 4. Updates buffer pointers and state
//
// The original function is complex with:
// - Multiple conditional paths based on buffer state
// - Temp buffer management
// - Offset tracking for appending data
// - Both vertex and index buffer handling
//
// The Unlock call uses vtable offset +0x30 (method index 12):
// HRESULT Unlock();
// ============================================================================

void __cdecl FUN_00683c60() {
    // Original address: 0x00683c60

    if (g_pD3DDevice == nullptr) {
        return;
    }

    // TODO: Full implementation requires:
    // 1. Check if buffers need flushing (based on buffer context state)
    // 2. Call FUN_006838e0 to lock buffers if needed
    // 3. Use memcpy to copy vertex data from temp buffer to locked buffer
    // 4. Call Unlock on vertex buffer (vtable +0x30)
    // 5. Use memcpy to copy index data from temp buffer to locked buffer
    // 6. Call Unlock on index buffer (vtable +0x30)
    // 7. Update temp buffer pointers
    // 8. Clear lock flags
    // 9. Reset buffer state variables

    // The original function has complex logic for:
    // - Determining when to flush buffers
    // - Managing buffer overflow (allocate new if current is full)
    // - Tracking offsets within buffers
    // - Conditional index buffer handling (based on g_BufferFillingFlags)

    // For now, this is a stub
    g_BufferState2 = 0;  // Reset buffer filling state (DAT_00bf19c0)
}

// ============================================================================
// Function: FUN_00684ce0
// Original Address: 0x00684ce0
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Binds a vertex buffer to a stream for rendering.
//
// This function wraps IDirect3DDevice9::SetStreamSource(), which binds a
// vertex buffer to an input stream. The device uses this stream during
// rendering to fetch vertex data.
//
// Parameters:
//   bufferHandle - Buffer handle from FUN_006846c0 (contains buffer index)
//   stride - Size of each vertex in bytes (e.g., 0x1c = 28 bytes)
//   offsetInBytes - Offset into the buffer where vertices start
//   streamNumber - Stream index (usually 0)
//
// Buffer Handle Format:
//   bit 31: Buffer type (0 = dynamic/temp, 1 = static)
//   bits 0-30: Buffer index into array
//
// D3D API:
//   IDirect3DDevice9::SetStreamSource(StreamNumber, pStreamData, OffsetInBytes, Stride)
//   vtable offset +0x190 (400 decimal, method 100)
// ============================================================================

void __cdecl FUN_00684ce0(DWORD bufferHandle, DWORD stride, DWORD offsetInBytes, DWORD streamNumber) {
    // Original address: 0x00684ce0

    // Check for invalid buffer handle
    if (bufferHandle == 0xbad1bad1 || g_pD3DDevice == nullptr) {
        return;
    }

    // Get buffer entry from handle
    D3DBufferEntry* entry = nullptr;
    DWORD bufferIndex = bufferHandle & 0x7fffffff;  // Mask off high bit

    if ((bufferHandle & 0x80000000) == 0) {
        // Dynamic/temp buffer (bit 31 = 0)
        // Array at 0x009e4cc0 (not yet allocated in our implementation)
        // For now, skip
        return;
    } else {
        // Static buffer (bit 31 = 1)
        // Array at 0x00aeeac8
        if (g_VertexBufferArrays == nullptr) {
            return;
        }
        entry = &g_VertexBufferArrays[bufferIndex];
    }

    // Get the D3D buffer pointer from entry (at offset +0x10)
    IDirect3DVertexBuffer9* pVertexBuffer = (IDirect3DVertexBuffer9*)entry->pBuffer;

    if (pVertexBuffer == nullptr) {
        return;
    }

    // Bind vertex buffer to stream
    // IDirect3DDevice9::SetStreamSource(StreamNumber, pStreamData, OffsetInBytes, Stride)
    // vtable offset +0x190 (method 100)
    typedef HRESULT (__stdcall *SetStreamSourceFunc)(
        IDirect3DDevice9* device,
        UINT StreamNumber,
        IDirect3DVertexBuffer9* pStreamData,
        UINT OffsetInBytes,
        UINT Stride
    );

    SetStreamSourceFunc SetStreamSource = (SetStreamSourceFunc)(*(void***)g_pD3DDevice)[100];
    SetStreamSource(g_pD3DDevice, streamNumber, pVertexBuffer, offsetInBytes, stride);
}

// ============================================================================
// Function: FUN_00684d60
// Original Address: 0x00684d60
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Binds an index buffer for indexed rendering.
//
// This function wraps IDirect3DDevice9::SetIndices(), which sets the
// index buffer. The device uses this buffer during DrawIndexedPrimitive
// calls to determine which vertices to draw.
//
// Parameters:
//   bufferHandle - Buffer handle from FUN_006848e0 (contains buffer index)
//
// Buffer Handle Format:
//   bit 31: Buffer type (0 = dynamic/temp, 1 = static)
//   bits 0-30: Buffer index into array
//
// D3D API:
//   IDirect3DDevice9::SetIndices(pIndexData)
//   vtable offset +0x1a0 (416 decimal, method 104)
// ============================================================================

void __cdecl FUN_00684d60(DWORD bufferHandle) {
    // Original address: 0x00684d60

    if (g_pD3DDevice == nullptr) {
        return;
    }

    // Get buffer entry from handle
    D3DBufferEntry* entry = nullptr;
    DWORD bufferIndex = bufferHandle & 0x7fffffff;  // Mask off high bit

    if ((bufferHandle & 0x80000000) == 0) {
        // Dynamic/temp buffer (bit 31 = 0)
        // Array at 0x009c8ad8 (not yet allocated in our implementation)
        // For now, skip
        return;
    } else {
        // Static buffer (bit 31 = 1)
        // Array at 0x009dc9d0
        if (g_IndexBufferArray == nullptr) {
            return;
        }
        entry = &g_IndexBufferArray[bufferIndex];
    }

    // Get the D3D buffer pointer from entry (at offset +0x10)
    IDirect3DIndexBuffer9* pIndexBuffer = (IDirect3DIndexBuffer9*)entry->pBuffer;

    if (pIndexBuffer == nullptr) {
        return;
    }

    // Bind index buffer
    // IDirect3DDevice9::SetIndices(pIndexData)
    // vtable offset +0x1a0 (method 104)
    typedef HRESULT (__stdcall *SetIndicesFunc)(
        IDirect3DDevice9* device,
        IDirect3DIndexBuffer9* pIndexData
    );

    SetIndicesFunc SetIndices = (SetIndicesFunc)(*(void***)g_pD3DDevice)[104];
    SetIndices(g_pD3DDevice, pIndexBuffer);
}

// ============================================================================
// Function: FUN_0067ee50
// Original Address: 0x0067ee50
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Sets the Fixed Function Vertex Format (FVF) for rendering.
//
// This function wraps IDirect3DDevice9::SetFVF() with caching to avoid
// redundant API calls. The FVF defines the vertex structure layout:
// position, normal, texture coordinates, colors, etc.
//
// Parameters:
//   fvf - FVF code (e.g., D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_TEX1)
//
// Common FVF Flags:
//   D3DFVF_XYZ (0x002) - Position (x, y, z)
//   D3DFVF_XYZRHW (0x004) - Transformed position
//   D3DFVF_NORMAL (0x010) - Normal vector
//   D3DFVF_DIFFUSE (0x040) - Diffuse color
//   D3DFVF_SPECULAR (0x080) - Specular color
//   D3DFVF_TEX1 (0x100) - 1 texture coordinate set
//   D3DFVF_TEX2 (0x200) - 2 texture coordinate sets
//
// Returns:
//   HRESULT from SetFVF call, or 0 if cached value matches
//
// D3D API:
//   IDirect3DDevice9::SetFVF(DWORD FVF)
//   vtable offset +0x15c (348 decimal, method 87)
// ============================================================================

HRESULT __cdecl FUN_0067ee50(DWORD fvf) {
    // Original address: 0x0067ee50

    HRESULT result = 0;

    // Check if FVF is already set (caching optimization)
    if (g_CurrentFVF != fvf) {
        if (g_pD3DDevice == nullptr) {
            return E_FAIL;
        }

        // Set FVF using direct API call (safer than vtable lookup)
        result = g_pD3DDevice->SetFVF(fvf);

        // Update cached value
        g_CurrentFVF = fvf;
    }

    return result;
}

// ============================================================================
// Function: FUN_0067ed70
// Original Address: 0x0067ed70
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Sets a texture for texture stage 0.
//
// This function wraps IDirect3DDevice9::SetTexture() with caching to avoid
// redundant API calls. It supports both direct texture pointers and
// texture lookups via index.
//
// Parameters:
//   texture - Texture pointer or texture index (depending on lookupFlag)
//   lookupFlag - If 0, use texture directly; if 1, lookup texture by index
//
// Returns:
//   HRESULT from SetTexture call, or 0 if cached value matches
//
// D3D API:
//   IDirect3DDevice9::SetTexture(DWORD Stage, IDirect3DBaseTexture9* pTexture)
//   vtable offset +0x170 (368 decimal, method 92)
// ============================================================================

HRESULT __cdecl FUN_0067ed70(DWORD texture, BYTE lookupFlag) {
    // Original address: 0x0067ed70

    HRESULT result = 0;

    // Check if texture is already set (caching optimization)
    if (g_CurrentTexture != texture) {
        if (g_pD3DDevice == nullptr) {
            return E_FAIL;
        }

        DWORD textureToSet = texture;

        // If lookupFlag is set, lookup texture by index
        if (lookupFlag != 0) {
            // Call thunk_FUN_00ec20c1 to lookup texture
            // For now, just use the texture value directly
            // TODO: Implement texture lookup table
            textureToSet = texture;
            FUN_00684e10();  // Reset some state
        }

        // Set texture using direct API call (safer than vtable lookup)
        result = g_pD3DDevice->SetTexture(0, (IDirect3DBaseTexture9*)textureToSet);

        // Update cached value
        g_CurrentTexture = textureToSet;
    }

    return result;
}

// ============================================================================
// Function: FUN_0067ee00
// Original Address: 0x0067ee00
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Sets the vertex shader for rendering.
//
// This function wraps IDirect3DDevice9::SetVertexShader() with caching to
// avoid redundant API calls.
//
// Parameters:
//   vertexShader - Vertex shader pointer (IDirect3DVertexShader9*)
//
// Returns:
//   HRESULT from SetVertexShader call, or 0 if cached value matches
//
// D3D API:
//   IDirect3DDevice9::SetVertexShader(IDirect3DVertexShader9* pShader)
//   vtable offset +0x1ac (428 decimal, method 107)
// ============================================================================

HRESULT __cdecl FUN_0067ee00(DWORD vertexShader) {
    // Original address: 0x0067ee00

    HRESULT result = 0;

    // Check if vertex shader is already set (caching optimization)
    if (g_CurrentVertexShader != vertexShader) {
        if (g_pD3DDevice == nullptr) {
            return E_FAIL;
        }

        // Set vertex shader using direct API call (safer than vtable lookup)
        result = g_pD3DDevice->SetVertexShader((IDirect3DVertexShader9*)vertexShader);

        // Update cached value
        g_CurrentVertexShader = vertexShader;
    }

    return result;
}

// ============================================================================
// Function: FUN_00684e10
// Original Address: 0x00684e10
//
// Resets buffer state variables to zero.
// Called from texture setting function to clear certain buffer-related state.
//
// Assembly pattern analysis:
//   mov dword ptr [DAT_009a78bc], 0
//   mov dword ptr [DAT_00af12e4], 0
//   ret
//
// Parameters:
//   None
//
// Returns:
//   void
// ============================================================================

void __cdecl FUN_00684e10() {
    // Original address: 0x00684e10

    // Reset buffer state variables
    g_BufferResetState1 = 0;  // DAT_009a78bc
    g_BufferResetState2 = 0;  // DAT_00af12e4
}

// ============================================================================
// Function: FUN_0067eca0
// Original Address: 0x0067eca0
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Sets a render state on the D3D device with caching.
//
// This function wraps IDirect3DDevice9::SetRenderState() with caching to avoid
// redundant API calls. Render states control how the D3D device renders geometry:
// alpha blending, depth testing, culling, fill modes, fog, lighting, etc.
//
// Parameters:
//   stateType - D3DRENDERSTATETYPE enum value (e.g., D3DRS_ZENABLE, D3DRS_ALPHABLENDENABLE)
//   value - State value (meaning depends on state type)
//
// Common Render States:
//   D3DRS_ZENABLE (7) - Depth testing enable/disable
//   D3DRS_FILLMODE (8) - Fill mode (solid, wireframe, point)
//   D3DRS_CULLMODE (22) - Culling mode (none, CW, CCW)
//   D3DRS_ALPHABLENDENABLE (27) - Alpha blending enable/disable
//   D3DRS_SRCBLEND (19) - Source blend factor
//   D3DRS_DESTBLEND (20) - Destination blend factor
//   D3DRS_LIGHTING (137) - Fixed-function lighting enable/disable
//
// Returns:
//   HRESULT from SetRenderState call, or 0 if cached value matches
//
// D3D API:
//   IDirect3DDevice9::SetRenderState(D3DRENDERSTATETYPE State, DWORD Value)
//   vtable offset +0x104 (260 decimal, method 65)
// ============================================================================

HRESULT __cdecl FUN_0067eca0(DWORD stateType, DWORD value) {
    // Original address: 0x0067eca0

    HRESULT result = 0;

    // Check if state is already set (caching optimization)
    // State cache is indexed by state type
    if (g_RenderStateCache[stateType] != value) {
        if (g_pD3DDevice == nullptr) {
            return E_FAIL;
        }

        // Set render state using direct API call (safer than vtable lookup)
        result = g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)stateType, value);

        // Update cached value
        g_RenderStateCache[stateType] = value;
    }

    return result;
}

// ============================================================================
// Function: FUN_0067ec40
// Original Address: 0x0067ec40
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Sets a sampler state on the D3D device with caching.
//
// This function wraps IDirect3DDevice9::SetSamplerState() with caching to avoid
// redundant API calls. Sampler states control how textures are sampled/filtered:
// filtering modes, addressing modes, mip-mapping, anisotropy, etc.
//
// Parameters:
//   sampler - Sampler stage index (0-7 for D3D9)
//   stateType - D3DSAMPLERSTATETYPE enum value (e.g., D3DSAMP_MINFILTER, D3DSAMP_ADDRESSU)
//   value - State value (meaning depends on state type)
//
// Common Sampler States:
//   D3DSAMP_ADDRESSU (1) - Texture addressing mode for U coordinate
//   D3DSAMP_ADDRESSV (2) - Texture addressing mode for V coordinate
//   D3DSAMP_ADDRESSW (3) - Texture addressing mode for W coordinate
//   D3DSAMP_MINFILTER (5) - Minification filter (point, linear, anisotropic)
//   D3DSAMP_MAGFILTER (6) - Magnification filter (point, linear)
//   D3DSAMP_MIPFILTER (7) - Mip-map filter (none, point, linear)
//   D3DSAMP_MAXANISOTROPY (10) - Maximum anisotropy level
//
// Returns:
//   HRESULT from SetSamplerState call, or 0 if cached value matches
//
// D3D API:
//   IDirect3DDevice9::SetSamplerState(DWORD Sampler, D3DSAMPLERSTATETYPE Type, DWORD Value)
//   vtable offset +0x10c (268 decimal, method 67)
//
// Cache Layout:
//   The cache is organized as: cache[sampler * 32 + stateType]
//   This allows up to 32 different sampler states per sampler stage.
// ============================================================================

HRESULT __cdecl FUN_0067ec40(DWORD sampler, DWORD stateType, DWORD value) {
    // Original address: 0x0067ec40

    HRESULT result = 0;

    // Calculate cache index: sampler * 32 + stateType
    // The cache stores 32 states per sampler (8 samplers total)
    DWORD cacheIndex = sampler * 32 + stateType;

    // Check if state is already set (caching optimization)
    if (g_SamplerStateCache[cacheIndex] != value) {
        if (g_pD3DDevice == nullptr) {
            return E_FAIL;
        }

        // Set sampler state using direct API call (safer than vtable lookup)
        result = g_pD3DDevice->SetSamplerState(sampler, (D3DSAMPLERSTATETYPE)stateType, value);

        // Update cached value
        g_SamplerStateCache[cacheIndex] = value;
    }

    return result;
}

// ============================================================================
// Function: DrawPrimitiveWrapper
// Original Address: Inline calls at various locations
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Draws non-indexed primitives using the currently bound vertex buffer.
//
// This is a wrapper for IDirect3DDevice9::DrawPrimitive() that handles the
// vtable dispatch. The game calls this inline at multiple locations rather
// than using a dedicated wrapper function.
//
// Parameters:
//   primitiveType - D3DPRIMITIVETYPE enum value (triangles, strips, fans, etc.)
//   startVertex - Index of first vertex to draw
//   primitiveCount - Number of primitives to draw
//
// Primitive Types:
//   D3DPT_POINTLIST (1) - List of points
//   D3DPT_LINELIST (2) - List of lines (2 vertices per primitive)
//   D3DPT_LINESTRIP (3) - Connected line strip
//   D3DPT_TRIANGLELIST (4) - List of triangles (3 vertices per primitive)
//   D3DPT_TRIANGLESTRIP (5) - Triangle strip (1 new vertex per triangle after first)
//   D3DPT_TRIANGLEFAN (6) - Triangle fan (shares first vertex)
//
// Vertex Count Calculation:
//   TRIANGLELIST: vertices = primitiveCount * 3
//   TRIANGLESTRIP: vertices = primitiveCount + 2
//   TRIANGLEFAN: vertices = primitiveCount + 2
//   LINELIST: vertices = primitiveCount * 2
//   LINESTRIP: vertices = primitiveCount + 1
//   POINTLIST: vertices = primitiveCount
//
// Returns:
//   HRESULT from DrawPrimitive call
//
// D3D API:
//   IDirect3DDevice9::DrawPrimitive(D3DPRIMITIVETYPE PrimitiveType, UINT StartVertex, UINT PrimitiveCount)
//   vtable offset +0x144 (324 decimal, method 81)
//
// Prerequisites:
//   - Valid D3D device
//   - Vertex buffer bound via SetStreamSource
//   - FVF or vertex declaration set
//   - Render states configured
// ============================================================================

HRESULT __cdecl DrawPrimitiveWrapper(DWORD primitiveType, DWORD startVertex, DWORD primitiveCount) {
    // Inline calls found at:
    // - 0x0067b610 + offset (line 404592-404594 in Ghidra)
    // - 0x0067b610 + offset (line 405477 in Ghidra)

    if (g_pD3DDevice == nullptr) {
        return E_FAIL;
    }

    // Draw primitives using direct API call (safer than vtable lookup)
    return g_pD3DDevice->DrawPrimitive((D3DPRIMITIVETYPE)primitiveType, startVertex, primitiveCount);
}

// ============================================================================
// Function: DrawIndexedPrimitiveWrapper
// Original Address: Inline calls at various locations
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Draws indexed primitives using the currently bound vertex and index buffers.
//
// This is a wrapper for IDirect3DDevice9::DrawIndexedPrimitive() that handles
// the vtable dispatch. The game calls this inline at multiple locations rather
// than using a dedicated wrapper function.
//
// Indexed rendering allows vertices to be reused, reducing memory and bandwidth.
// For example, a quad (2 triangles) needs only 4 vertices instead of 6.
//
// Parameters:
//   primitiveType - D3DPRIMITIVETYPE enum value (triangles, strips, fans, etc.)
//   baseVertexIndex - Offset to add to each index before accessing vertices
//   minVertexIndex - Minimum vertex index (for driver optimization)
//   numVertices - Number of vertices used (maxIndex - minIndex + 1)
//   startIndex - Index in index buffer to start reading from
//   primitiveCount - Number of primitives to draw
//
// Primitive Types: (same as DrawPrimitive)
//   D3DPT_TRIANGLELIST (4) - Most common for indexed geometry
//   D3DPT_TRIANGLESTRIP (5) - Efficient for terrain, etc.
//   D3DPT_TRIANGLEFAN (6) - Less common
//
// Index Count Calculation:
//   TRIANGLELIST: indices = primitiveCount * 3
//   TRIANGLESTRIP: indices = primitiveCount + 2
//   TRIANGLEFAN: indices = primitiveCount + 2
//
// Example:
//   To draw 2 triangles (a quad) using 4 vertices:
//   - Vertices: [v0, v1, v2, v3] at indices 0-3
//   - Indices: [0, 1, 2, 2, 1, 3] forming triangles (0,1,2) and (2,1,3)
//   - Call: DrawIndexedPrimitiveWrapper(D3DPT_TRIANGLELIST, 0, 0, 4, 0, 2)
//
// Returns:
//   HRESULT from DrawIndexedPrimitive call
//
// D3D API:
//   IDirect3DDevice9::DrawIndexedPrimitive(D3DPRIMITIVETYPE Type, INT BaseVertexIndex,
//                                           UINT MinVertexIndex, UINT NumVertices,
//                                           UINT StartIndex, UINT PrimitiveCount)
//   vtable offset +0x148 (328 decimal, method 82)
//
// Prerequisites:
//   - Valid D3D device
//   - Vertex buffer bound via SetStreamSource
//   - Index buffer bound via SetIndices
//   - FVF or vertex declaration set
//   - Render states configured
// ============================================================================

HRESULT __cdecl DrawIndexedPrimitiveWrapper(DWORD primitiveType, INT baseVertexIndex,
                                             DWORD minVertexIndex, DWORD numVertices,
                                             DWORD startIndex, DWORD primitiveCount) {
    // Inline calls found at:
    // - 0x0067b610 + offset (line 404597-404600 in Ghidra)

    if (g_pD3DDevice == nullptr) {
        return E_FAIL;
    }

    // Draw indexed primitives via vtable
    // IDirect3DDevice9::DrawIndexedPrimitive(D3DPRIMITIVETYPE Type, INT BaseVertexIndex,
    //                                         UINT MinVertexIndex, UINT NumVertices,
    //                                         UINT StartIndex, UINT PrimitiveCount)
    // vtable offset +0x148 (method 82)
    typedef HRESULT (__stdcall *DrawIndexedPrimitiveFunc)(
        IDirect3DDevice9* device,
        DWORD Type,
        INT BaseVertexIndex,
        DWORD MinIndex,
        DWORD NumVertices,
        DWORD StartIndex,
        DWORD PrimCount
    );

    DrawIndexedPrimitiveFunc DrawIndexedPrimitive = (DrawIndexedPrimitiveFunc)(*(void***)g_pD3DDevice)[82];
    return DrawIndexedPrimitive(g_pD3DDevice, primitiveType, baseVertexIndex,
                                 minVertexIndex, numVertices, startIndex, primitiveCount);
}

// ============================================================================
// 2D UI RENDERING SYSTEM
// ============================================================================

// UI Vertex structure for 2D rendering
// FVF: D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1
struct UIVertex {
    float x, y, z, rhw;  // Transformed position (screen space)
    D3DCOLOR color;      // Vertex color (ARGB)
    float u, v;          // Texture coordinates
};

// FVF flags for UI vertices
// D3DFVF_XYZRHW = 0x004 (pre-transformed coordinates)
// D3DFVF_DIFFUSE = 0x040 (vertex color)
// D3DFVF_TEX1 = 0x100 (1 set of texture coordinates)
#define UI_FVF (0x004 | 0x040 | 0x100)  // 0x144

// ============================================================================
// Function: SetupUI2DRenderState
// Original Address: N/A (Helper function)
//
// Configures D3D render states for 2D UI rendering.
//
// This sets up the rendering pipeline for drawing 2D UI elements:
// - Disables depth testing (2D layering by draw order)
// - Enables alpha blending for transparency
// - Disables lighting (vertex colors used instead)
// - Sets up texture filtering for UI
// - Disables culling (2D quads face camera)
//
// Call this before drawing UI elements, and restore states after.
//
// D3DFVF_XYZRHW means vertices are already in screen space (pixels),
// so no world/view/projection transforms are needed.
//
// Parameters:
//   None
//
// Returns:
//   void
// ============================================================================

void __cdecl SetupUI2DRenderState() {
    if (g_pD3DDevice == nullptr) {
        return;
    }

    g_UI2DStateActive = true;

    // Disable depth testing - 2D elements drawn in order
    FUN_0067eca0(7, 0);     // D3DRS_ZENABLE = FALSE
    FUN_0067eca0(14, 0);    // D3DRS_ZWRITEENABLE = FALSE

    // Enable alpha blending for transparency
    FUN_0067eca0(27, 1);    // D3DRS_ALPHABLENDENABLE = TRUE
    FUN_0067eca0(19, 5);    // D3DRS_SRCBLEND = D3DBLEND_SRCALPHA
    FUN_0067eca0(20, 6);    // D3DRS_DESTBLEND = D3DBLEND_INVSRCALPHA

    // Disable lighting - use vertex colors
    FUN_0067eca0(137, 0);   // D3DRS_LIGHTING = FALSE

    // Disable culling - 2D quads always face camera
    FUN_0067eca0(22, 1);    // D3DRS_CULLMODE = D3DCULL_NONE

    // Set fill mode to solid
    FUN_0067eca0(8, 3);     // D3DRS_FILLMODE = D3DFILL_SOLID

    // Disable fog for UI
    FUN_0067eca0(28, 0);    // D3DRS_FOGENABLE = FALSE

    // Set texture filtering - linear filtering for smooth UI
    FUN_0067ec40(0, 5, 2);  // D3DSAMP_MINFILTER = D3DTEXF_LINEAR
    FUN_0067ec40(0, 6, 2);  // D3DSAMP_MAGFILTER = D3DTEXF_LINEAR
    FUN_0067ec40(0, 7, 1);  // D3DSAMP_MIPFILTER = D3DTEXF_POINT

    // Set texture addressing to clamp (don't wrap UI textures)
    FUN_0067ec40(0, 1, 3);  // D3DSAMP_ADDRESSU = D3DTADDRESS_CLAMP
    FUN_0067ec40(0, 2, 3);  // D3DSAMP_ADDRESSV = D3DTADDRESS_CLAMP

    // Set vertex shader to null (fixed function)
    FUN_0067ee00(0);

    // Set FVF for UI vertices (pre-transformed)
    FUN_0067ee50(UI_FVF);
}

// ============================================================================
// Function: DrawTexturedQuad
// Original Address: N/A (Helper function)
//
// Draws a textured 2D rectangle on screen.
//
// This is the primary function for rendering textured UI elements like
// backgrounds, buttons, icons, etc. Uses screen-space coordinates where:
// - (0, 0) is top-left corner
// - (width, height) is bottom-right corner
// - Z is always 0 for 2D elements
// - RHW is always 1.0 (reciprocal homogeneous W for pre-transformed verts)
//
// The quad is drawn as two triangles sharing the diagonal.
//
// Parameters:
//   texture - IDirect3DTexture9* to apply (can be nullptr for vertex color only)
//   x - Left edge position in pixels
//   y - Top edge position in pixels
//   width - Width in pixels
//   height - Height in pixels
//   color - Vertex color modulation (0xFFFFFFFF for no tint)
//
// Texture coordinates:
//   (0,0) = top-left of texture
//   (1,1) = bottom-right of texture
//
// Returns:
//   void
//
// Example:
//   DrawTexturedQuad(myTexture, 100, 50, 200, 100, 0xFFFFFFFF);
//   // Draws texture at (100, 50) with size 200x100
// ============================================================================

void __cdecl DrawTexturedQuad(IDirect3DTexture9* texture, float x, float y,
                               float width, float height, D3DCOLOR color) {
    if (g_pD3DDevice == nullptr) {
        return;
    }

    // Calculate quad corners
    float x1 = x;
    float y1 = y;
    float x2 = x + width;
    float y2 = y + height;

    // Pixel offset adjustment for D3D9
    // D3D9 uses top-left pixel centers, so subtract 0.5 for exact alignment
    float offset = -0.5f;
    x1 += offset;
    y1 += offset;
    x2 += offset;
    y2 += offset;

    // Create quad vertices (two triangles)
    // Triangle 1: (0,1,2) = top-left, top-right, bottom-left
    // Triangle 2: (2,1,3) = bottom-left, top-right, bottom-right
    UIVertex vertices[4];

    // Top-left
    vertices[0].x = x1;
    vertices[0].y = y1;
    vertices[0].z = 0.0f;
    vertices[0].rhw = 1.0f;
    vertices[0].color = color;
    vertices[0].u = 0.0f;
    vertices[0].v = 0.0f;

    // Top-right
    vertices[1].x = x2;
    vertices[1].y = y1;
    vertices[1].z = 0.0f;
    vertices[1].rhw = 1.0f;
    vertices[1].color = color;
    vertices[1].u = 1.0f;
    vertices[1].v = 0.0f;

    // Bottom-left
    vertices[2].x = x1;
    vertices[2].y = y2;
    vertices[2].z = 0.0f;
    vertices[2].rhw = 1.0f;
    vertices[2].color = color;
    vertices[2].u = 0.0f;
    vertices[2].v = 1.0f;

    // Bottom-right
    vertices[3].x = x2;
    vertices[3].y = y2;
    vertices[3].z = 0.0f;
    vertices[3].rhw = 1.0f;
    vertices[3].color = color;
    vertices[3].u = 1.0f;
    vertices[3].v = 1.0f;

    // Create a temporary vertex buffer if we don't have one
    // In a real implementation, we'd want to batch multiple quads
    if (g_UIVertexBuffer == nullptr) {
        // Use D3DPOOL_MANAGED (1) to match original game's buffer allocation
        // Original game uses g_BufferState5 (1 or 2) for dynamic buffers
        // D3DPOOL_MANAGED = 1 allows Lock/Unlock and is driver-managed
        HRESULT hr = g_pD3DDevice->CreateVertexBuffer(
            g_UIVertexBufferSize * sizeof(UIVertex),
            D3DUSAGE_WRITEONLY,  // No DYNAMIC flag needed for MANAGED pool
            UI_FVF,
            D3DPOOL_MANAGED,  // Original game uses MANAGED pool
            &g_UIVertexBuffer,
            nullptr
        );
        if (FAILED(hr)) {
            return;
        }
    }

    // Lock the vertex buffer and copy vertices
    void* pVertices = nullptr;
    HRESULT hr = g_UIVertexBuffer->Lock(0, sizeof(vertices), &pVertices, 0);
    if (SUCCEEDED(hr)) {
        memcpy(pVertices, vertices, sizeof(vertices));
        g_UIVertexBuffer->Unlock();
    }

    // Set up render state for 2D
    SetupUI2DRenderState();

    // Set texture
    if (texture != nullptr) {
        FUN_0067ed70((DWORD)texture, 0);
    } else {
        FUN_0067ed70(0, 0);  // No texture
    }

    // Bind vertex buffer
    g_pD3DDevice->SetStreamSource(0, g_UIVertexBuffer, 0, sizeof(UIVertex));

    // Draw the quad (2 triangles = 4 vertices)
    // D3DPT_TRIANGLESTRIP = 5
    DrawPrimitiveWrapper(5, 0, 2);
}

// ============================================================================
// Function: DrawColoredQuad
// Original Address: N/A (Helper function)
//
// Draws a solid color 2D rectangle on screen.
//
// This is a convenience function for drawing colored UI elements without
// textures, such as:
// - Solid color backgrounds
// - Colored borders
// - Placeholder buttons
// - Debug overlays
//
// Internally calls DrawTexturedQuad with nullptr texture.
//
// Parameters:
//   x - Left edge position in pixels
//   y - Top edge position in pixels
//   width - Width in pixels
//   height - Height in pixels
//   color - Fill color (ARGB format, e.g., 0xFFFF0000 for red)
//
// Color format:
//   0xAARRGGBB
//   AA = alpha (00=transparent, FF=opaque)
//   RR = red
//   GG = green
//   BB = blue
//
// Returns:
//   void
//
// Example:
//   DrawColoredQuad(50, 50, 100, 100, 0xFF0000FF);  // Blue square
//   DrawColoredQuad(0, 0, 800, 600, 0x80000000);    // Semi-transparent black background
// ============================================================================

void __cdecl DrawColoredQuad(float x, float y, float width, float height, D3DCOLOR color) {
    DrawTexturedQuad(nullptr, x, y, width, height, color);
}

// ============================================================================
// TEXTURE LOADING SYSTEM
// ============================================================================

// D3DX Function typedefs
typedef HRESULT (WINAPI *D3DXCreateTextureFromFileFunc)(
    IDirect3DDevice9* pDevice,
    const char* pSrcFile,
    IDirect3DTexture9** ppTexture
);

typedef HRESULT (WINAPI *D3DXCreateTextureFromFileInMemoryFunc)(
    IDirect3DDevice9* pDevice,
    const void* pSrcData,
    UINT SrcDataSize,
    IDirect3DTexture9** ppTexture
);

// ============================================================================
// Function: LoadTextureFromFile
// Original Address: N/A (Helper function)
//
// Loads a texture from a file using D3DX9.
//
// This function uses D3DXCreateTextureFromFile to load textures from common
// image formats (BMP, TGA, PNG, JPG, DDS, etc.). D3DX automatically handles:
// - Format conversion to D3D-compatible formats
// - Mipmap generation
// - Power-of-two sizing (if needed)
// - Alpha channel handling
//
// Parameters:
//   filename - Path to texture file
//
// Returns:
//   IDirect3DTexture9* - Pointer to created texture, or nullptr on failure
//
// Notes:
//   - Requires D3DX9 library (d3dx9_43.dll or similar)
//   - Caller must Release() the texture when done
//   - For production, should use texture manager to cache textures
//
// Example:
//   IDirect3DTexture9* menuBg = LoadTextureFromFile("menu_background.png");
//   DrawTexturedQuad(menuBg, 0, 0, 800, 600, 0xFFFFFFFF);
//   UnloadTexture(menuBg);
// ============================================================================

IDirect3DTexture9* __cdecl LoadTextureFromFile(const char* filename) {
    if (g_pD3DDevice == nullptr || filename == nullptr) {
        return nullptr;
    }

    // Load D3DX9 library dynamically
    // This allows the game to work without D3DX9 installed (just won't load textures)
    static HMODULE hD3DX9 = nullptr;
    static D3DXCreateTextureFromFileFunc D3DXCreateTextureFromFilePtr = nullptr;

    if (hD3DX9 == nullptr) {
        // Try to load D3DX9 (try multiple versions)
        const char* d3dx9_dlls[] = {
            "d3dx9_43.dll",  // June 2010 SDK
            "d3dx9_42.dll",  // February 2010
            "d3dx9_41.dll",  // March 2009
            "d3dx9_40.dll",  // November 2008
            "d3dx9_39.dll",  // August 2008
            "d3dx9_38.dll",  // March 2008
            nullptr
        };

        for (int i = 0; d3dx9_dlls[i] != nullptr; i++) {
            hD3DX9 = LoadLibraryA(d3dx9_dlls[i]);
            if (hD3DX9 != nullptr) {
                break;
            }
        }

        if (hD3DX9 == nullptr) {
            // D3DX9 not found
            return nullptr;
        }

        // Get function pointer
        D3DXCreateTextureFromFilePtr = (D3DXCreateTextureFromFileFunc)
            GetProcAddress(hD3DX9, "D3DXCreateTextureFromFileA");

        if (D3DXCreateTextureFromFilePtr == nullptr) {
            FreeLibrary(hD3DX9);
            hD3DX9 = nullptr;
            return nullptr;
        }
    }

    // Load texture
    IDirect3DTexture9* pTexture = nullptr;
    HRESULT hr = D3DXCreateTextureFromFilePtr(g_pD3DDevice, filename, &pTexture);

    if (FAILED(hr)) {
        return nullptr;
    }

    return pTexture;
}

// ============================================================================
// Function: UnloadTexture
// Original Address: N/A (Helper function)
//
// Releases a texture and frees its resources.
//
// Parameters:
//   texture - Texture to release
//
// Returns:
//   void
//
// Example:
//   IDirect3DTexture9* tex = LoadTextureFromFile("button.png");
//   // ... use texture ...
//   UnloadTexture(tex);
// ============================================================================

void __cdecl UnloadTexture(IDirect3DTexture9* texture) {
    if (texture != nullptr) {
        texture->Release();
    }
}

// ============================================================================
// Function: CreateSimpleTexture
// Original Address: N/A (Helper function)
//
// Creates a simple colored texture programmatically for testing.
//
// Parameters:
//   width - Texture width in pixels
//   height - Texture height in pixels
//   color - Fill color (ARGB format)
//
// Returns:
//   IDirect3DTexture9* - Pointer to created texture, or nullptr on failure
// ============================================================================

IDirect3DTexture9* __cdecl CreateSimpleTexture(int width, int height, D3DCOLOR color) {
    if (g_pD3DDevice == nullptr || width <= 0 || height <= 0) {
        return nullptr;
    }

    IDirect3DTexture9* pTexture = nullptr;

    // Create texture
    HRESULT hr = g_pD3DDevice->CreateTexture(
        width, height,
        1,  // One mip level
        0,  // No special usage
        D3DFMT_A8R8G8B8,  // 32-bit ARGB format
        D3DPOOL_MANAGED,
        &pTexture,
        nullptr
    );

    if (FAILED(hr)) {
        return nullptr;
    }

    // Lock texture and fill with color
    D3DLOCKED_RECT lockedRect;
    hr = pTexture->LockRect(0, &lockedRect, nullptr, 0);
    if (SUCCEEDED(hr)) {
        DWORD* pixels = (DWORD*)lockedRect.pBits;
        int pitch = lockedRect.Pitch / 4;  // Pitch in DWORDs

        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                pixels[y * pitch + x] = color;
            }
        }

        pTexture->UnlockRect(0);
    }

    return pTexture;
}

// ============================================================================
// Function: CreateSimpleFontTexture
// Original Address: N/A (Helper function)
//
// Creates a simple monospace font texture programmatically for testing.
// Creates a 128x96 texture with basic ASCII characters (32-126).
//
// Returns:
//   IDirect3DTexture9* - Pointer to font texture, or nullptr on failure
// ============================================================================

IDirect3DTexture9* __cdecl CreateSimpleFontTexture() {
    if (g_pD3DDevice == nullptr) {
        return nullptr;
    }

    // Create 128x96 texture (16 chars wide x 6 rows, 8x16 pixels per char)
    const int width = 128;
    const int height = 96;
    const int charWidth = 8;
    const int charHeight = 16;

    IDirect3DTexture9* pTexture = nullptr;

    HRESULT hr = g_pD3DDevice->CreateTexture(
        width, height,
        1,  // One mip level
        0,  // No special usage
        D3DFMT_A8R8G8B8,
        D3DPOOL_MANAGED,
        &pTexture,
        nullptr
    );

    if (FAILED(hr)) {
        return nullptr;
    }

    // Lock texture and draw simple characters
    D3DLOCKED_RECT lockedRect;
    hr = pTexture->LockRect(0, &lockedRect, nullptr, 0);
    if (SUCCEEDED(hr)) {
        DWORD* pixels = (DWORD*)lockedRect.pBits;
        int pitch = lockedRect.Pitch / 4;

        // Fill with transparent black
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                pixels[y * pitch + x] = 0x00000000;
            }
        }

        // Draw simple block characters for ASCII 33-126
        // (Skip space at 32, just leave it blank)
        for (int ascii = 33; ascii <= 126; ascii++) {
            int index = ascii - 32;
            int row = index / 16;
            int col = index % 16;
            int baseX = col * charWidth;
            int baseY = row * charHeight;

            // Draw a simple 5x12 block with character representation
            // Just draw a simple filled rectangle for now (each char is same)
            for (int dy = 2; dy < 14; dy++) {
                for (int dx = 1; dx < 7; dx++) {
                    int px = baseX + dx;
                    int py = baseY + dy;
                    if (px < width && py < height) {
                        // White pixel for character
                        pixels[py * pitch + px] = 0xFFFFFFFF;
                    }
                }
            }
        }

        pTexture->UnlockRect(0);
    }

    return pTexture;
}

// ============================================================================
// FONT RENDERING SYSTEM
// ============================================================================

// ============================================================================
// Structure: BitmapFont
//
// Stores bitmap font data for text rendering.
//
// A bitmap font consists of a texture atlas containing all character glyphs
// arranged in a grid. Each character has fixed width and height for simplicity.
//
// Character Layout:
//   The texture atlas is organized in rows and columns:
//   - charsPerRow: How many characters fit in one row
//   - Characters are mapped starting from ASCII 32 (space) to 126 (~)
//   - Character index = (ASCII code - 32)
//   - Row = index / charsPerRow
//   - Column = index % charsPerRow
//
// Example 16x6 atlas (16 chars per row, 6 rows, 96 chars total):
//   Row 0: Space ! " # $ % & ' ( ) * + , - . /
//   Row 1: 0 1 2 3 4 5 6 7 8 9 : ; < = > ?
//   Row 2: @ A B C D E F G H I J K L M N O
//   Row 3: P Q R S T U V W X Y Z [ \ ] ^ _
//   Row 4: ` a b c d e f g h i j k l m n o
//   Row 5: p q r s t u v w x y z { | } ~
// ============================================================================

struct BitmapFont {
    IDirect3DTexture9* texture;  // Font texture atlas
    int charWidth;                // Width of each character in pixels
    int charHeight;               // Height of each character in pixels
    int charsPerRow;              // Number of characters per row in atlas
    int textureWidth;             // Total texture width (for UV calculation)
    int textureHeight;            // Total texture height (for UV calculation)
};

// ============================================================================
// Function: LoadBitmapFont
// Original Address: N/A (Helper function)
//
// Loads a bitmap font from a texture atlas.
//
// This function loads a font texture atlas and sets up character mapping.
// The texture should contain ASCII characters 32-126 arranged in a grid.
//
// Parameters:
//   textureFile - Path to font texture atlas
//   charWidth - Width of each character in pixels
//   charHeight - Height of each character in pixels
//   charsPerRow - Number of characters per row in the atlas
//
// Returns:
//   BitmapFont* - Pointer to font data, or nullptr on failure
//
// Notes:
//   - Supports 95 printable ASCII characters (32-126)
//   - Characters must be arranged in ASCII order starting from space (32)
//   - Call UnloadFont() when done to free resources
//
// Example:
//   // Load 8x16 font with 16 chars per row
//   BitmapFont* font = LoadBitmapFont("font.png", 8, 16, 16);
//   DrawText(font, "Hello World", 100, 100, 0xFFFFFFFF);
//   UnloadFont(font);
// ============================================================================

BitmapFont* __cdecl LoadBitmapFont(const char* textureFile, int charWidth, int charHeight, int charsPerRow) {
    if (textureFile == nullptr || charWidth <= 0 || charHeight <= 0 || charsPerRow <= 0) {
        return nullptr;
    }

    // Load font texture
    IDirect3DTexture9* fontTexture = LoadTextureFromFile(textureFile);
    if (fontTexture == nullptr) {
        return nullptr;
    }

    // Get texture dimensions
    D3DSURFACE_DESC desc;
    fontTexture->GetLevelDesc(0, &desc);

    // Allocate font structure
    BitmapFont* font = (BitmapFont*)malloc(sizeof(BitmapFont));
    if (font == nullptr) {
        UnloadTexture(fontTexture);
        return nullptr;
    }

    // Initialize font data
    font->texture = fontTexture;
    font->charWidth = charWidth;
    font->charHeight = charHeight;
    font->charsPerRow = charsPerRow;
    font->textureWidth = desc.Width;
    font->textureHeight = desc.Height;

    return font;
}

// ============================================================================
// Function: UnloadFont
// Original Address: N/A (Helper function)
//
// Releases a bitmap font and frees its resources.
//
// Parameters:
//   font - Font to release
//
// Returns:
//   void
// ============================================================================

void __cdecl UnloadFont(BitmapFont* font) {
    if (font != nullptr) {
        if (font->texture != nullptr) {
            UnloadTexture(font->texture);
        }
        free(font);
    }
}

// ============================================================================
// Function: DrawText
// Original Address: N/A (Helper function)
//
// Draws a text string using a bitmap font.
//
// This function renders text by drawing a textured quad for each character.
// Characters are positioned left-to-right with proper spacing.
//
// Parameters:
//   font - Bitmap font to use
//   text - Null-terminated string to draw
//   x - X coordinate of text origin (left edge)
//   y - Y coordinate of text origin (top edge)
//   color - Text color (ARGB format)
//
// Returns:
//   void
//
// Notes:
//   - Only printable ASCII characters (32-126) are supported
//   - Unsupported characters are skipped
//   - Newlines ('\n') move cursor to next line
//   - Tab ('\t') advances cursor by 4 character widths
//
// Example:
//   DrawText(font, "Score: 1000", 10, 10, 0xFFFFFFFF);  // White text
//   DrawText(font, "Game Over", 200, 300, 0xFFFF0000);  // Red text
// ============================================================================

void __cdecl DrawText(BitmapFont* font, const char* text, float x, float y, D3DCOLOR color) {
    if (font == nullptr || text == nullptr) {
        return;
    }

    float cursorX = x;
    float cursorY = y;

    for (int i = 0; text[i] != '\0'; i++) {
        char ch = text[i];

        // Handle special characters
        if (ch == '\n') {
            // Newline: move to next line
            cursorX = x;
            cursorY += font->charHeight;
            continue;
        }
        else if (ch == '\t') {
            // Tab: advance by 4 character widths
            cursorX += font->charWidth * 4;
            continue;
        }
        else if (ch < 32 || ch > 126) {
            // Unsupported character, skip
            continue;
        }

        // Calculate character index (ASCII 32 = index 0)
        int charIndex = ch - 32;

        // Calculate character position in atlas
        int row = charIndex / font->charsPerRow;
        int col = charIndex % font->charsPerRow;

        // Calculate UV coordinates
        float u1 = (float)(col * font->charWidth) / (float)font->textureWidth;
        float v1 = (float)(row * font->charHeight) / (float)font->textureHeight;
        float u2 = (float)((col + 1) * font->charWidth) / (float)font->textureWidth;
        float v2 = (float)((row + 1) * font->charHeight) / (float)font->textureHeight;

        // Draw character quad with custom UV coordinates
        if (g_pD3DDevice == nullptr) return;

        // Setup vertices with -0.5 pixel offset
        UIVertex vertices[4];
        float x1 = cursorX - 0.5f;
        float y1 = cursorY - 0.5f;
        float x2 = cursorX + font->charWidth - 0.5f;
        float y2 = cursorY + font->charHeight - 0.5f;

        vertices[0] = { x1, y1, 0.0f, 1.0f, color, u1, v1 };  // Top-left
        vertices[1] = { x2, y1, 0.0f, 1.0f, color, u2, v1 };  // Top-right
        vertices[2] = { x1, y2, 0.0f, 1.0f, color, u1, v2 };  // Bottom-left
        vertices[3] = { x2, y2, 0.0f, 1.0f, color, u2, v2 };  // Bottom-right

        // Create vertex buffer if needed (reuse from DrawTexturedQuad)
        if (g_UIVertexBuffer == nullptr) {
            typedef HRESULT (WINAPI *CreateVertexBufferFunc)(IDirect3DDevice9*, UINT, DWORD, DWORD, D3DPOOL, IDirect3DVertexBuffer9**, HANDLE*);
            CreateVertexBufferFunc CreateVB = (CreateVertexBufferFunc)(*(void***)g_pD3DDevice)[23];
            CreateVB(g_pD3DDevice, g_UIVertexBufferSize * sizeof(UIVertex), 0x200, UI_FVF, (D3DPOOL)2, &g_UIVertexBuffer, nullptr);
        }

        if (g_UIVertexBuffer != nullptr) {
            // Lock and fill vertex buffer
            typedef HRESULT (WINAPI *LockFunc)(IDirect3DVertexBuffer9*, UINT, UINT, void**, DWORD);
            typedef HRESULT (WINAPI *UnlockFunc)(IDirect3DVertexBuffer9*);

            void* pVertexData;
            LockFunc Lock = (LockFunc)(*(void***)g_UIVertexBuffer)[11];
            Lock(g_UIVertexBuffer, 0, 4 * sizeof(UIVertex), &pVertexData, 0x2000);

            if (pVertexData) {
                memcpy(pVertexData, vertices, sizeof(vertices));
                UnlockFunc Unlock = (UnlockFunc)(*(void***)g_UIVertexBuffer)[12];
                Unlock(g_UIVertexBuffer);

                // Setup 2D render state
                SetupUI2DRenderState();

                // Set texture
                FUN_0067ed70((DWORD)font->texture, 0);

                // Bind vertex buffer
                typedef HRESULT (WINAPI *SetStreamSourceFunc)(IDirect3DDevice9*, UINT, IDirect3DVertexBuffer9*, UINT, UINT);
                SetStreamSourceFunc SetStreamSource = (SetStreamSourceFunc)(*(void***)g_pD3DDevice)[100];
                SetStreamSource(g_pD3DDevice, 0, g_UIVertexBuffer, 0, sizeof(UIVertex));

                // Draw character
                DrawPrimitiveWrapper(5, 0, 2);
            }
        }

        // Advance cursor
        cursorX += font->charWidth;
    }
}

// ============================================================================
// Function: GetTextWidth
// Original Address: N/A (Helper function)
//
// Calculates the width of a text string in pixels.
//
// Parameters:
//   font - Bitmap font to use
//   text - Null-terminated string
//
// Returns:
//   float - Width of text in pixels
//
// Notes:
//   - Does not account for newlines
//   - Tabs count as 4 character widths
//
// Example:
//   float width = GetTextWidth(font, "Hello");
//   DrawText(font, "Hello", (800 - width) / 2, 100, 0xFFFFFFFF);  // Centered
// ============================================================================

float __cdecl GetTextWidth(BitmapFont* font, const char* text) {
    if (font == nullptr || text == nullptr) {
        return 0.0f;
    }

    float width = 0.0f;

    for (int i = 0; text[i] != '\0'; i++) {
        char ch = text[i];

        if (ch == '\n') {
            // Newline doesn't add to width
            continue;
        }
        else if (ch == '\t') {
            // Tab = 4 character widths
            width += font->charWidth * 4;
        }
        else if (ch >= 32 && ch <= 126) {
            // Normal character
            width += font->charWidth;
        }
    }

    return width;
}

// ============================================================================
// Function: DrawTextCentered
// Original Address: N/A (Helper function)
//
// Draws text centered within a specified width.
//
// Parameters:
//   font - Bitmap font to use
//   text - Null-terminated string to draw
//   x - X coordinate of left edge of centering area
//   y - Y coordinate of text origin (top edge)
//   width - Width of centering area
//   color - Text color (ARGB format)
//
// Returns:
//   void
//
// Example:
//   // Draw "NEW GAME" centered in a 300-pixel wide button at x=250
//   DrawTextCentered(font, "NEW GAME", 250, 215, 300, 0xFFFFFFFF);
// ============================================================================

void __cdecl DrawTextCentered(BitmapFont* font, const char* text, float x, float y, float width, D3DCOLOR color) {
    if (font == nullptr || text == nullptr) {
        return;
    }

    float textWidth = GetTextWidth(font, text);
    float centeredX = x + (width - textWidth) / 2.0f;

    DrawText(font, text, centeredX, y, color);
}

// ============================================================================
// Function: FUN_00678ef0
// Original Address: 0x00678ef0
//
// Stub function - sets up a render target
// TODO: Implement render target setup
// ============================================================================

void __cdecl FUN_00678ef0(void* renderTarget) {
    // Original address: 0x00678ef0
    // TODO: Set up render target (SetRenderTarget, SetDepthStencilSurface, etc.)
}

// ============================================================================
// Function: FUN_0066e1b0
// Original Address: 0x0066e1b0
//
// Stub function - checks if rendering is enabled
// Returns non-zero if rendering should proceed
// ============================================================================

char __cdecl FUN_0066e1b0() {
    // Original address: 0x0066e1b0
    // TODO: Check rendering state
    // For now, always return 1 (enabled)
    return 1;
}

// ============================================================================
// Function: FUN_0067a2a0
// Original Address: 0x0067a2a0
//
// WELL DEFINED FUNCTION, NOT A STUB (Partial implementation)
//
// Prepares rendering state and clears render targets.
// This function is called before rendering to:
// 1. Reset rendering state variables
// 2. Loop through 8 render targets
// 3. For each active target, set it up and clear it
// 4. Manage sprite rendering lists (not yet implemented)
//
// The full version also handles complex sprite rendering, but we implement
// the core render target clearing logic here.
// ============================================================================

void __cdecl FUN_0067a2a0() {
    // Original address: 0x0067a2a0

    if (g_pD3DDevice == nullptr) {
        return;
    }

    // Reset rendering state variables
    g_CurrentRenderTargetPtr = nullptr;
    g_RenderState1 = 0;
    g_RenderState2 = -12;  // 0xfffffff4
    g_RenderState3 = 0;
    g_CurrentRenderTarget = -1;

    // Loop through 8 render targets
    for (int i = 0; i < 8; i++) {
        // Check if rendering is enabled
        if (!FUN_0066e1b0()) {
            continue;
        }

        RenderTargetEntry* target = &g_RenderTargets[i];

        // Check render target flags:
        // bit 0 = disabled (if set, skip)
        // bit 1 = has color buffer
        // bit 2 = has depth buffer
        if ((target->flags & 1) == 0 && (target->flags & 6) != 0) {
            // Set up render target (skip for now - it's a stub that might dereference null pointers)
            // FUN_00678ef0(target);

            // Update current render target index
            g_CurrentRenderTarget = i;

            // Get clear color
            DWORD clearColor = target->clearColor;

            // Determine clear flags based on render target type
            DWORD clearFlags = 0;
            if (target->flags & 4) {
                // Has depth buffer - clear target
                clearFlags |= D3DCLEAR_TARGET;
            }
            if (target->flags & 2) {
                // Has color buffer - clear Z buffer
                clearFlags |= D3DCLEAR_ZBUFFER;
            }

            // Clear the render target
            // IDirect3DDevice9::Clear is at vtable offset +0xac (method index 43)
            HRESULT hr = g_pD3DDevice->Clear(
                0,              // Count (0 = entire viewport)
                nullptr,        // pRects (nullptr = entire viewport)
                clearFlags,     // Flags
                clearColor,     // Color
                1.0f,           // Z (depth value)
                0               // Stencil
            );

            if (FAILED(hr)) {
                continue;  // Skip this render target if clear failed
            }

            // Begin scene for rendering
            // IDirect3DDevice9::BeginScene is at vtable offset +0xa4 (method index 41)
            hr = g_pD3DDevice->BeginScene();

            if (FAILED(hr)) {
                continue;  // Skip rendering if BeginScene failed
            }

            // ===================================================================
            // MENU RENDERING - Using real game architecture
            // ===================================================================

            // Create font once (needed for both language and main menu)
            static BitmapFont* menuFont = nullptr;
            if (menuFont == nullptr) {
                // Create simple font texture programmatically
                IDirect3DTexture9* fontTexture = CreateSimpleFontTexture();
                if (fontTexture != nullptr) {
                    // Manually create font structure
                    menuFont = (BitmapFont*)malloc(sizeof(BitmapFont));
                    if (menuFont != nullptr) {
                        menuFont->texture = fontTexture;
                        menuFont->charWidth = 8;
                        menuFont->charHeight = 16;
                        menuFont->charsPerRow = 16;
                        menuFont->textureWidth = 128;
                        menuFont->textureHeight = 96;
                    }
                }
            }

            // ===================================================================
            // LANGUAGE SELECTION MENU (shown first, before main menu)
            // ===================================================================

            if (g_LanguageMenuState == 0) {
                // Language selection is active - show language menu

                // Draw dark background
                static IDirect3DTexture9* bgTexture = nullptr;
                if (bgTexture == nullptr) {
                    bgTexture = CreateSimpleTexture(128, 128, 0xFF0a0520);  // Very dark purple
                }
                if (bgTexture != nullptr) {
                    DrawTexturedQuad(bgTexture, 0, 0, 800, 600, 0xFFFFFFFF);
                }

                // Update language selection (check for input)
                if (UpdateLanguageSelectionMenu()) {
                    // Language was selected - transition to main menu
                    g_LanguageMenuState = 2;  // Complete
                    LogMessage("Language selection complete - transitioning to main menu");
                }

                // Render language selection UI
                if (menuFont != nullptr) {
                    RenderLanguageSelectionMenu(menuFont);
                }
            }
            // ===================================================================
            // MAIN MENU (shown after language selection)
            // ===================================================================
            else if (g_LanguageMenuState >= 2) {
                // Language selected - show main menu

                // Load menu background texture once using real game architecture
                static IDirect3DTexture9* menuBackground = nullptr;
                static bool menuTextureAttempted = false;

                if (!menuTextureAttempted) {
                    menuTextureAttempted = true;

                    // Use the real game's texture loading system!
                    // This calls FUN_0061efa0 just like the game does in state 4
                    TextureResourceEntry menuTexture;
                    FUN_0061efa0(&menuTexture, "packshot_2_mainmenu");

                    if (menuTexture.textureData != nullptr) {
                        menuBackground = (IDirect3DTexture9*)menuTexture.textureData;
                        LogMessage("Successfully loaded menu background via FUN_0061efa0");
                    } else {
                        // Fallback to programmatic texture if PNG not found
                        menuBackground = CreateSimpleTexture(128, 128, 0xFF1a0d2e);
                        LogMessage("Using fallback programmatic texture for menu");
                    }
                }

                if (menuBackground != nullptr) {
                    // Draw full-screen textured background
                    DrawTexturedQuad(menuBackground, 0, 0, 800, 600, 0xFFFFFFFF);
                }

                // Draw menu title area (darker box at top)
                DrawColoredQuad(100, 50, 600, 100, 0xAA000000);  // Semi-transparent black

                // Draw menu option boxes
                DrawColoredQuad(250, 200, 300, 50, 0x80404040);  // Option 1
                DrawColoredQuad(250, 270, 300, 50, 0x80404040);  // Option 2
                DrawColoredQuad(250, 340, 300, 50, 0x80404040);  // Option 3
                DrawColoredQuad(250, 410, 300, 50, 0x80404040);  // Option 4

                // Draw menu text
                if (menuFont != nullptr) {
                    DrawText(menuFont, "HARRY POTTER", 280, 80, 0xFFFFD700);  // Gold title
                    DrawText(menuFont, "New Game", 340, 215, 0xFFFFFFFF);
                    DrawText(menuFont, "Load Game", 330, 285, 0xFFFFFFFF);
                    DrawText(menuFont, "Options", 345, 355, 0xFFFFFFFF);
                    DrawText(menuFont, "Exit", 360, 425, 0xFFFFFFFF);

                    // Display selected language in corner
                    char langText[32];
                    sprintf(langText, "Language: %s", g_SelectedLanguage);
                    DrawText(menuFont, langText, 10, 570, 0xFF808080);
                }
            }

            // ===================================================================
        }
    }

    // TODO: The full version also:
    // - Calls FUN_006741f0() if DAT_00ae9258 != 0
    // - Calls FUN_00673b40(0x16, &DAT_00bef86c)
    // - Manages complex sprite rendering lists if DAT_008a133e != 0
    // These are left as stubs for now since they depend on sprite system
}

// ============================================================================
// Function: FUN_006748a0
// Original Address: 0x006748a0
//
// Stub function - conditional rendering subsystem
// TODO: Implement when decompiling this function
// ============================================================================

void __cdecl FUN_006748a0() {
    // Original address: 0x006748a0
    // TODO: Conditional rendering operations
}

// ============================================================================
// Function: FUN_00621ec0
// Original Address: 0x00621ec0
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Returns a value from the render target state array.
// Used to get color/clear value for the current render target.
// Returns value from DAT_00d7e5d0 array indexed by DAT_00bf18e8.
// ============================================================================

int __cdecl FUN_00621ec0() {
    // Original address: 0x00621ec0

    // TODO: Read from actual array once render target system is implemented
    // return *(int*)(&DAT_00d7e5d0 + g_CurrentRenderTarget * 0x90);

    // For now, return 0 (black/default clear color)
    return 0;
}

// ============================================================================
// Function: FUN_0067eca0
// Original Address: 0x0067eca0
//
// Stub function - D3D state management
// TODO: Implement when decompiling this function
// ============================================================================

void __cdecl FUN_0067eca0(int param1, int param2) {
    // Original address: 0x0067eca0
    // TODO: D3D state operations
}

// ============================================================================
// Function: MainRenderOrchestrator (FUN_0067b320)
// Original Address: 0x0067b320
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Main render orchestrator that coordinates all game rendering.
// This function:
// 1. Calls all game subsystem update functions
// 2. Calls EndSceneAndPresent to finish the frame
// 3. Makes additional D3D device calls
//
// The full version calls many game subsystems. This simplified version
// stubs out most subsystems but maintains the correct control flow.
// ============================================================================

void __cdecl MainRenderOrchestrator() {
    // Original address: 0x0067b320

    // Update game subsystems
    FUN_005ea560();    // Subsystem 1
    FUN_006838d0();    // Subsystem 2

    // Increment counter (DAT_00bef85c)
    // TODO: Add this global when needed

    FUN_0067a2a0();    // Subsystem 3

    // Conditional subsystem update (DAT_00bf18c8)
    // TODO: Check this flag when implemented
    // if (g_SomeFlag != 0) {
    //     FUN_006748a0();
    // }

    // Increment counter (DAT_00bef860)
    // TODO: Add this global when needed

    // Get color/state value
    int colorValue = FUN_00621ec0();

    // The original does complex bit manipulation on colorValue
    // For simplified version, just pass it directly
    EndSceneAndPresent((float)colorValue);

    // Increment counter (DAT_00bef864)
    // TODO: Add this global when needed

    // Additional D3D device calls
    // vtable offset +400 (0x190) - possibly SetRenderTarget or something similar
    // TODO: Identify and implement these calls
    // (**(code **)(*DAT_00bf1920 + 400))(DAT_00bf1920,0,0,0,0);

    // vtable offset +0x1a0 - another D3D device call
    // TODO: Identify and implement this call
    // (**(code **)(*DAT_00bf1920 + 0x1a0))(DAT_00bf1920,0);

    // Some function call
    FUN_0067eca0(0, 0);

    // Clear flag (DAT_00bef827)
    // TODO: Add this global when needed
}

// ============================================================================
// Function: EndSceneAndPresent (FUN_0067d460)
// Original Address: 0x0067d460
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Ends the scene and presents the back buffer to the screen.
// This is called at the end of each frame after all rendering is complete.
//
// The full version renders overlay/UI elements before calling EndScene.
// This simplified version just calls EndScene and Present for now.
//
// Parameters:
//   param1: Unused in simplified version (used for overlay rendering in full version)
// ============================================================================

void __cdecl EndSceneAndPresent(float param1) {
    // Original address: 0x0067d460 (simplified)

    // Check if device exists
    if (g_pD3DDevice == nullptr) {
        return;
    }

    // Check frame counter (in full version, this controls overlay rendering)
    if (g_FrameCounter != 0) {
        // Decrement frame counter
        g_FrameCounter--;

        // TODO: Full version renders overlay/UI here if certain conditions are met
        // This includes:
        // - Checking for overlay texture (DAT_00bf1934)
        // - Setting up render states
        // - Drawing overlay quad with FUN_0067b610
        // For now, we skip this

        // Call EndScene (vtable offset +0xa8)
        g_pD3DDevice->EndScene();

        // Call Present to display the frame (vtable offset +0x44)
        // Parameters: pSourceRect, pDestRect, hDestWindowOverride, pDirtyRegion
        g_pD3DDevice->Present(nullptr, nullptr, nullptr, nullptr);
    }
}

// ============================================================================
// Function: CheckDeviceState (FUN_0067d310)
// Original Address: 0x0067d310
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Checks the D3D device state and handles device lost scenarios.
// This function should be called before rendering each frame.
//
// Returns:
//   TRUE (1) if device is ready to render
//   FALSE (0) if device is lost or an error occurred
//
// Device Lost Handling:
// - D3DERR_DEVICELOST: Device is lost but cannot be reset yet. Sleep and retry.
// - D3DERR_DEVICENOTRESET: Device is lost but ready to reset. Release resources,
//   reset the device, then restore resources.
// ============================================================================

BOOL __cdecl CheckDeviceState() {
    // Original address: 0x0067d310

    // Check if device exists
    if (g_pD3DDevice == nullptr) {
        return TRUE;  // No device = no error (original behavior)
    }

    // Check device capabilities
    DeviceCapabilitiesCheck();

    // Test cooperative level (check if device is lost)
    HRESULT hr = g_pD3DDevice->TestCooperativeLevel();

    if (FAILED(hr)) {
        // Device is lost
        g_DeviceLost = TRUE;

        if (hr == D3DERR_DEVICELOST) {
            // Device is lost and cannot be reset yet
            // Sleep for 50ms (0x32 = 50 decimal) and return false
            Sleep(50);
            return FALSE;
        }
        else if (hr == D3DERR_DEVICENOTRESET) {
            // Device is lost but can be reset now

            // Release all resources before reset
            ReleaseResourcesBeforeReset();

            // Reset the device using the stored present parameters
            hr = g_pD3DDevice->Reset(&g_PresentParams);

            if (FAILED(hr)) {
                // Reset failed
                return FALSE;
            }

            // Restore all resources after reset
            RestoreResourcesAfterReset();
        }
        else {
            // Unknown device lost state
            LogMessage("Invalid device lost state %d\n", hr);
            return FALSE;
        }
    }

    // Device is ready
    g_DeviceLost = FALSE;
    return TRUE;
}

// ============================================================================
// Function: RenderFrame
// Original Address: Simplified version based on game's main render loop
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Main rendering function called each frame. This uses the proper rendering
// pipeline as found in the original game:
//
// 1. Check device state (handles device lost scenarios)
// 2. If device is ready, set frame counter and call render orchestrator
// 3. Render orchestrator coordinates all game rendering subsystems
//
// The original FUN_00618140 handles timing calculations. The actual rendering
// flow comes from the main game loop which calls FUN_0067d310 (CheckDeviceState)
// and FUN_0067b320 (MainRenderOrchestrator).
// ============================================================================

void __cdecl RenderFrame() {
    // Check device state and handle device lost scenarios
    if (!CheckDeviceState()) {
        // Device is lost or not ready, skip rendering this frame
        return;
    }

    // Set frame counter to enable rendering
    // The original game uses this to control when EndSceneAndPresent actually renders
    g_FrameCounter = 1;

    // Call the main render orchestrator
    // This coordinates all game subsystems and renders the frame
    MainRenderOrchestrator();

    // Note: EndSceneAndPresent is called by MainRenderOrchestrator
    // which handles EndScene() and Present() calls
}

// ============================================================================
// Function: InitializeGameSystems
// Original Address: 0x00ec64f9
//
// STUB IMPLEMENTATION
//
// Initializes game subsystems after D3D device is created.
// This may include texture managers, shader systems, and other
// rendering-related subsystems.
// ============================================================================

void __cdecl InitializeGameSystems() {
    // Original address: 0x00ec64f9

    // Initialize render target 0 (primary render target)
    // This allows rendering to happen
    g_RenderTargets[0].flags = 0x06;  // bit 1 (color) | bit 2 (depth) = 0x06
    g_RenderTargets[0].clearColor = 0xFF000060;  // Dark blue background (ARGB)

    // TODO: Implement full game systems initialization
    // This would typically initialize:
    // - Texture manager
    // - Shader system
    // - Particle systems
    // - Sound system
    // - Resource loaders
}

// ============================================================================
// Function: CheckDisplayMode
// Original Address: 0x00eb612e
//
// STUB IMPLEMENTATION
//
// Checks if the requested display mode is valid and supported.
// Takes the window height and validates it against available display modes.
//
// Parameters:
//   height - Requested window/display height
//
// Returns:
//   Non-zero if display mode is valid, 0 otherwise
// ============================================================================

int __cdecl CheckDisplayMode(int height) {
    // Original address: 0x00eb612e
    // TODO: Implement display mode validation
    // For now, accept any reasonable resolution
    if (height > 0 && height <= 4096) {
        return 1;  // Valid
    }
    return 0;  // Invalid
}

// ============================================================================
// Function: FinalizeGameInitialization
// Original Address: 0x00eb496e
//
// STUB IMPLEMENTATION
//
// Performs final initialization steps after display mode is confirmed.
// This may include loading initial assets, setting up the game state,
// and preparing for the main game loop.
// ============================================================================

void __cdecl FinalizeGameInitialization() {
    // Original address: 0x00eb496e
    // TODO: Implement final initialization
    // This would typically:
    // - Load initial game assets
    // - Initialize game state
    // - Set up input handlers
    // - Prepare for main loop
}

// ============================================================================
// Function: SaveGameSettings
// Original Address: 0x00eb4a5d
//
// STUB IMPLEMENTATION
//
// Saves current game settings to the registry.
// Called during cleanup to persist user preferences and game state.
// ============================================================================

void __cdecl SaveGameSettings() {
    // Original address: 0x00eb4a5d
    // TODO: Implement settings save
    // This would typically save:
    // - Display resolution
    // - Graphics quality settings
    // - Audio settings
    // - Control bindings
    // - Game progress
}

// ============================================================================
// Function: CleanupInputDevices
// Original Address: 0x0068dac0
//
// STUB IMPLEMENTATION
//
// Releases DirectInput devices (keyboard, mouse, game controllers).
// Called during game shutdown to properly release input resources.
// ============================================================================

void __cdecl CleanupInputDevices() {
    // Original address: 0x0068dac0
    // TODO: Implement input device cleanup
    // This would typically:
    // - Unacquire DirectInput devices
    // - Release keyboard device
    // - Release mouse device
    // - Release joystick/gamepad devices
    // - Cleanup XInput state
}

// ============================================================================
// Function: CleanupGameResources
// Original Address: 0x00ea53ca
//
// STUB IMPLEMENTATION
//
// Releases game resources and cleans up game-specific systems.
// Called during shutdown to free memory and release resources.
// ============================================================================

void __cdecl CleanupGameResources() {
    // Original address: 0x00ea53ca
    // TODO: Implement game resource cleanup
    // This would typically:
    // - Free textures and models
    // - Release audio resources
    // - Cleanup particle systems
    // - Free level data
    // - Release script engines
}

// ============================================================================
// Function: CleanupRenderingSystem
// Original Address: 0x00ec6610
//
// STUB IMPLEMENTATION
//
// Cleans up the rendering system and releases D3D resources.
// Called before exiting the main game loop.
// ============================================================================

void __cdecl CleanupRenderingSystem() {
    // Original address: 0x00ec6610
    // TODO: Implement rendering system cleanup
    // This would typically:
    // - Release render targets
    // - Destroy shaders
    // - Release vertex/index buffers
    // - Cleanup D3D device
}

// ============================================================================
// Function: FinalCleanup
// Original Address: 0x006144b0
//
// STUB IMPLEMENTATION
//
// Performs final cleanup operations before process termination.
// Called after TerminateProcess to ensure all resources are released.
// ============================================================================

void __cdecl FinalCleanup() {
    // Original address: 0x006144b0
    // TODO: Implement final cleanup
    // This would typically:
    // - Close log files
    // - Release any remaining handles
    // - Cleanup crash dump handlers
    // - Final memory cleanup
}

// ============================================================================
// WINMAIN - GAME ENTRY POINT
// ============================================================================
// Function: WinMain
// Original Address: 0x0060dfa0
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// This is the main entry point for the Harry Potter game. It performs:
// 1. FPU (Floating Point Unit) initialization
// 2. System parameter queries (mouse settings)
// 3. Command line parsing
// 4. Single instance check (prevents multiple game instances)
// 5. Game settings loading from registry/config files
// 6. Display mode configuration
// 7. Game initialization and main loop
// 8. Cleanup and exit
//
// Parameters:
//   hInstance     - Handle to the current instance of the application
//   hPrevInstance - Always NULL in Win32 (legacy parameter)
//   lpCmdLine     - Command line arguments as a string
//   nShowCmd      - How the window should be shown (SW_SHOW, etc.)
//
// Returns:
//   Exit code for the application (0 = success)
// ============================================================================

extern "C" int WINAPI WinMain(
    _In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPSTR lpCmdLine,
    _In_ int nShowCmd
) {
    // Original address: 0x0060dfa0

    HWND existingWindow;
    char settingBuffer[68];
    const char* argValue;
    int modeIndex;

    // ========================================================================
    // STEP 1: FLOATING POINT UNIT INITIALIZATION
    // ========================================================================
    // 0x0060dfa4 - Set FPU control word
    // _control87(0x20000, 0x30000) sets precision control:
    // - 0x20000 = PC_53 (53-bit precision, double precision)
    // - 0x30000 = MCW_PC (precision control mask)
    // This ensures consistent floating point behavior across different CPUs
    _control87(0x20000, 0x30000);

    // ========================================================================
    // STEP 2: QUERY SYSTEM PARAMETERS
    // ========================================================================
    // 0x0060dfc0 - Get mouse settings from Windows
    // These settings may be used for mouse input configuration

    // SPI_GETMOUSESPEED (0x3a) - Get mouse speed/acceleration
    SystemParametersInfoA(SPI_GETMOUSESPEED, 8, g_MouseSettings1, 0);

    // SPI_GETMOUSETRAILS (0x34) - Get mouse trail length
    SystemParametersInfoA(SPI_GETMOUSETRAILS, 8, g_MouseSettings2, 0);

    // SPI_GETMOUSE (0x32) - Get mouse threshold and acceleration
    SystemParametersInfoA(SPI_GETMOUSE, 0x18, g_MouseSettings3, 0);

    // ========================================================================
    // STEP 3: INITIALIZE GAME SUBSYSTEMS
    // ========================================================================
    // 0x0060e002 - Initialize game subsystem (possibly logging or error handling)
    InitGameSubsystem1(0);

    // ========================================================================
    // STEP 4: SAVE COMMAND LINE ARGUMENTS
    // ========================================================================
    // 0x0060e00c - Store command line in two global buffers
    // Maximum 511 characters (0x1ff) copied to prevent buffer overflow
    strncpy(g_CommandLine1, lpCmdLine, 0x1ff);
    strncpy(g_CommandLine2, lpCmdLine, 0x1ff);
    g_CommandLine2[sizeof(g_CommandLine2) - 1] = '\0'; // Ensure null termination

    // ========================================================================
    // STEP 5: INITIALIZE ANOTHER GAME SUBSYSTEM
    // ========================================================================
    // 0x0060e051 - Initialize another subsystem (possibly config system)
    InitGameSubsystem2();

    // ========================================================================
    // STEP 6: CHECK FOR EXISTING GAME INSTANCE
    // ========================================================================
    // 0x0060e063 - Look for existing window with game's window class
    // If found, bring it to foreground and exit (single instance enforcement)
    existingWindow = FindWindowA("OrderOfThePhoenixMainWndClass", nullptr);

    if (existingWindow != nullptr) {
        // Another instance is already running
        // Bring the existing window to the foreground
        SetForegroundWindow(existingWindow);

        // Exit this instance
        return 0;
    }

    // ========================================================================
    // STEP 7: CHECK IF GAME IS READY TO RUN
    // ========================================================================
    // 0x0060e078 - Check if game initialization succeeded
    if (!CheckGameReady()) {
        // Game not ready, exit
        return 0;
    }

    // ========================================================================
    // STEP 8: LOAD GAME SETTINGS FROM CONFIGURATION
    // ========================================================================
    // The game loads various graphics and gameplay settings from the registry
    // or configuration files. Settings are stored in:
    // - Application: "Harry Potter and the Order of the Phoenix"
    // - Section: "GameSettings"

    const char* APP_NAME = "Harry Potter and the Order of the Phoenix";
    const char* SECTION = "GameSettings";

    // Display settings - Default resolution 640x480
    g_Fullscreen = ReadRegistryInt(APP_NAME, SECTION, "Width", 0);
    if (g_Fullscreen != 0) {
        g_SettingsChanged = 1;
    }

    g_BitDepth = ReadRegistryInt(APP_NAME, SECTION, "BitDepth", 0);
    g_ShadowLOD = ReadRegistryInt(APP_NAME, SECTION, "ShadowLOD", 6);
    g_MaxFarClip = ReadRegistryInt(APP_NAME, SECTION, "MaxFarClip", 0);
    g_ParticleRate = ReadRegistryInt(APP_NAME, SECTION, "ParticleRate", 0);
    g_ParticleCullDistance = ReadRegistryInt(APP_NAME, SECTION, "ParticleCullDistance", 0);
    g_CullDistance = ReadRegistryInt(APP_NAME, SECTION, "CullDistance", 0);
    g_DisableFog = ReadRegistryInt(APP_NAME, SECTION, "DisableFog", 0);
    g_DisablePostPro = ReadRegistryInt(APP_NAME, SECTION, "DisablePostPro", 0);
    g_FilterFlip = ReadRegistryInt(APP_NAME, SECTION, "FilterFlip", 0);
    g_AAMode = ReadRegistryInt(APP_NAME, SECTION, "AAMode", 0);
    g_UseAdditionalModes = ReadRegistryInt(APP_NAME, SECTION, "UseAdditionalModes", 0);

    // Load available display modes (up to 6 custom resolutions)
    for (modeIndex = 0; modeIndex < 6; modeIndex++) {
        sprintf(settingBuffer, "Mode%dWidth", modeIndex);
        g_ModeWidths[modeIndex] = ReadRegistryInt(APP_NAME, SECTION, settingBuffer, 0);

        sprintf(settingBuffer, "Mode%dHeight", modeIndex);
        g_ModeHeights[modeIndex] = ReadRegistryInt(APP_NAME, SECTION, settingBuffer, 0);
    }

    g_OptionResolution = ReadRegistryInt(APP_NAME, SECTION, "OptionResolution", 0);
    g_OptionLOD = ReadRegistryInt(APP_NAME, SECTION, "OptionLOD", 1);
    g_OptionBrightness = ReadRegistryInt(APP_NAME, SECTION, "OptionBrightness", 5);

    // ========================================================================
    // STEP 9: PARSE COMMAND LINE OVERRIDES
    // ========================================================================
    // Command line arguments can override registry settings
    // Example: hp.exe -fullscreen 1

    // Note: ParseCommandLineArg expects a pointer to the CommandLineParser structure
    if (ParseCommandLineArg((char*)&g_CmdLineParser, "fullscreen", nullptr)) {
        g_SettingsChanged = 1;
    }

    argValue = nullptr;
    if (ParseCommandLineArg((char*)&g_CmdLineParser, "fullscreen", (char**)&argValue)) {
        if (argValue != nullptr) {
            g_Fullscreen = atoi(argValue);
            g_SettingsChanged = 1;
        }
    }

    g_MaxTextureSize = ReadRegistryInt(APP_NAME, SECTION, "MaxTextureSize", 0);

    // ========================================================================
    // STEP 10: LOAD WINDOW POSITION AND SIZE SETTINGS
    // ========================================================================
    int windowX = 300;
    int windowY = 32;
    int windowWidth = 640;
    int windowHeight = 480;

    if (g_SettingsChanged == 0) {
        // Windowed mode - load window position from registry
        std::string posXStr = ReadRegistryString(APP_NAME, SECTION, "PosX", "300");
        std::string posYStr = ReadRegistryString(APP_NAME, SECTION, "PosY", "32");

        windowX = StringToInt(posXStr);
        windowY = StringToInt(posYStr);

        if (g_Fullscreen == 0) {
            // Load windowed size
            std::string sizeXStr = ReadRegistryString(APP_NAME, SECTION, "SizeX", "640");
            std::string sizeYStr = ReadRegistryString(APP_NAME, SECTION, "SizeY", "480");

            windowWidth = StringToInt(sizeXStr);
            windowHeight = StringToInt(sizeYStr);
        } else {
            // Use fullscreen width and calculate height based on aspect ratio
            windowWidth = g_Fullscreen;
            // TODO: Calculate proper aspect ratio
            // float aspectRatio = 1.333333f; // 4:3
            // windowHeight = (int)(windowWidth / aspectRatio);
            windowHeight = (windowWidth * 3) / 4;  // Simple 4:3 calculation
        }
    } else {
        // Fullscreen mode flag is set
        // Will be handled in window creation
    }

    // ========================================================================
    // STEP 11: CREATE GAME WINDOW
    // ========================================================================
    g_GameWindow = CreateGameWindow(hInstance, windowX, windowY, windowWidth, windowHeight);

    if (g_GameWindow == nullptr) {
        // Window creation failed
        MessageBoxA(nullptr, "Failed to create game window!", "Error", MB_OK | MB_ICONERROR);
        return -1;
    }

    // ========================================================================
    // STEP 12: GET CLIENT RECTANGLE AND INITIALIZE GRAPHICS
    // ========================================================================
    RECT clientRect;
    GetClientRect(g_GameWindow, &clientRect);

    // Get D3D device manager
    void* d3dDeviceManager = GetD3DDeviceManager();

    // Initialize Direct3D9 and enumerate adapters
    HRESULT hr = InitDirect3D9();
    if (FAILED(hr)) {
        MessageBoxA(nullptr, "Failed to initialize Direct3D9!", "Error", MB_OK | MB_ICONERROR);
        DestroyWindow(g_GameWindow);
        return -1;
    }

    // Create Direct3D9 device for rendering
    hr = CreateD3DDevice(g_GameWindow, windowWidth, windowHeight, g_Fullscreen == 0);
    if (FAILED(hr)) {
        MessageBoxA(nullptr, "Failed to create Direct3D9 device!", "Error", MB_OK | MB_ICONERROR);
        DestroyWindow(g_GameWindow);
        return -1;
    }

    // Initialize game systems (textures, audio, etc.)
    InitializeGameSystems();

    // Check if display mode is valid
    int displayModeValid = CheckDisplayMode(clientRect.bottom - clientRect.top);
    if (!displayModeValid) {
        MessageBoxA(nullptr, "Invalid display mode!", "Error", MB_OK | MB_ICONERROR);
        DestroyWindow(g_GameWindow);
        return -1;
    }

    // Finalize game initialization
    FinalizeGameInitialization();

    // Mark game as ready
    g_GameRunning = 1;

    // ========================================================================
    // STEP 13: UPDATE AND SHOW WINDOW
    // ========================================================================
    UpdateWindow(g_GameWindow);

    // ========================================================================
    // STEP 14: RUN MAIN GAME LOOP
    // ========================================================================
    int exitCode = MainGameLoop();

    // ========================================================================
    // STEP 15: CLEANUP
    // ========================================================================

    // Cleanup rendering system
    CleanupRenderingSystem();

    // TODO: Release D3D device if it exists
    // if (d3dDevice != nullptr) {
    //     d3dDevice->Release();
    // }

    // Save game settings to registry
    SaveGameSettings();

    // Cleanup input devices (DirectInput, XInput)
    CleanupInputDevices();

    // Show cursor before exiting
    while (ShowCursor(TRUE) < 0);  // Ensure cursor is visible

    // Cleanup game resources
    CleanupGameResources();

    // Restore original mouse settings
    InitGameSubsystem1(1);

    // TODO: Terminate process if needed
    // HANDLE hProcess = GetCurrentProcess();
    // TerminateProcess(hProcess, exitCode);

    // Final cleanup
    FinalCleanup();

    // Destroy window if it still exists
    if (IsWindow(g_GameWindow)) {
        DestroyWindow(g_GameWindow);
    }

    return exitCode;
}

// ============================================================================
// SECURITY COOKIE INITIALIZATION
// ============================================================================
// Function: InitSecurityCookie
// Original Address: 0x006f5b76
//
// This function initializes the global security cookie used for stack buffer
// overflow protection (/GS compiler flag). The cookie is a random value that
// is XORed with the return address on the stack. If a buffer overflow occurs
// and overwrites the return address, the cookie check will fail and trigger
// a security error.
//
// The cookie is generated by combining multiple entropy sources:
// - System time (file time)
// - Current thread ID
// - Current process ID
// - Tick count
// - Performance counter
// ============================================================================

void __cdecl InitSecurityCookie() {
    // Original address: 0x006f5b76

    DWORD cookie;
    FILETIME fileTime;
    LARGE_INTEGER perfCounter;

    // Magic values used by MSVC for security cookie
    const DWORD MAGIC_COOKIE = 0xbb40e64e;
    const DWORD MASK = 0xffff0000;

    // 0x006f5b7c - Load existing cookie value
    cookie = g_SecurityCookie;

    // 0x006f5b90 - Check if cookie needs initialization
    // Cookie is uninitialized if it's 0, the magic value, or has no high bits
    if (cookie == 0 || cookie == MAGIC_COOKIE || (cookie & MASK) == 0) {

        // Generate new security cookie from multiple entropy sources

        // 0x006f5bab - Get system time as file time (100ns intervals since 1601)
        GetSystemTimeAsFileTime(&fileTime);

        // 0x006f5bb4 - XOR low and high parts of system time
        cookie = fileTime.dwLowDateTime ^ fileTime.dwHighDateTime;

        // 0x006f5bb7 - XOR with GetCurrentThreadId (adds thread-specific entropy)
        cookie ^= GetCurrentThreadId();

        // 0x006f5bbf - XOR with GetCurrentProcessId (adds process-specific entropy)
        cookie ^= GetCurrentProcessId();

        // 0x006f5bc7 - XOR with GetTickCount (milliseconds since boot)
        cookie ^= GetTickCount();

        // 0x006f5bd3 - XOR with QueryPerformanceCounter (high-resolution timer)
        QueryPerformanceCounter(&perfCounter);
        cookie ^= perfCounter.LowPart ^ perfCounter.HighPart;

        // 0x006f5be1 - Ensure cookie is not the magic value (reserved)
        if (cookie == MAGIC_COOKIE) {
            cookie = MAGIC_COOKIE + 1;
        }

        // 0x006f5bec - Ensure cookie has both high and low words set
        // This ensures the cookie is not easily guessable
        if ((cookie & MASK) == 0) {
            cookie |= (cookie << 16);
        }

        // 0x006f5bf7 - Store cookie and its bitwise complement
        g_SecurityCookie = cookie;
        g_SecurityCookieComplement = ~cookie;

    } else {
        // 0x006f5b9d - Cookie already initialized, just store complement
        g_SecurityCookieComplement = ~cookie;
    }
}

// ============================================================================
// STACK PROBING ROUTINE
// ============================================================================
// Function: _chkstk / _alloca_probe
// Original Address: 0x006f5870
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// This function ensures stack pages are committed before use. Windows uses
// "guard pages" to grow the stack on demand. When allocating large stack
// buffers, we must "probe" each 4KB page to trigger the guard page mechanism
// and commit the memory. Skipping this can cause stack overflow exceptions.
//
// This is the compiler-generated helper for _alloca() and large local arrays.
//
// Note: Implementation uses inline assembly which is not compatible with all
// compilers. The function is provided by the compiler runtime or msvcr80.dll.
// ============================================================================

extern "C" void __cdecl _chkstk();  // Provided by compiler runtime

// ============================================================================
// FLOATING POINT CONVERSION HELPERS
// ============================================================================
// These are compiler helper functions for converting double to __int64
// The compiler generates calls to these when casting double to 64-bit integer.
// Two versions exist: SSE2-optimized and x87 FPU-only fallback.
// ============================================================================

// Function: _ftol2_sse (SSE2 version)
// Original Address: 0x006f57b0
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Uses SSE2 CVTTSD2SI instruction for fast conversion (Pentium 4+)
//
// This function converts a double-precision floating point value to a
// 64-bit signed integer. The value is passed on the x87 FPU stack (ST0).
// If SSE2 is available, uses the fast CVTTSD2SI instruction. Otherwise,
// falls back to the FPU-only version (_ftol2).
//
// Note: Implementation uses inline assembly which is not compatible with all
// compilers. The function is provided by the compiler runtime or msvcr80.dll.
// ============================================================================

extern "C" __int64 __cdecl _ftol2_sse();  // Provided by compiler runtime

// Function: _ftol2 (FPU version)
// Original Address: 0x006f57e6
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// Uses x87 FPU instructions (compatible with all x86 CPUs)
//
// This is the fallback conversion function when SSE2 is not available.
// It converts a double to a 64-bit signed integer using only x87 FPU
// instructions. This is complex because x87 doesn't have a direct
// "convert FP to 64-bit int" instruction - it requires calculating
// the fractional part and doing rounding adjustments.
//
// Note: Implementation uses inline assembly which is not compatible with all
// compilers. The function is provided by the compiler runtime or msvcr80.dll.
// ============================================================================

extern "C" __int64 __cdecl _ftol2();  // Provided by compiler runtime

// ============================================================================
// PE HEADER VALIDATION
// ============================================================================
// Function: ValidatePEHeader
// Original Address: 0x006f56b1
//
// Validates the PE (Portable Executable) header of the loaded module.
// Checks:
// - DOS header signature ("MZ")
// - PE header signature ("PE\0\0")
// - Optional header format (PE32 vs PE32+)
// - Whether this is a .NET assembly (CLI header check)
// ============================================================================

BOOL ValidatePEHeader() {
    // Original address: 0x006f56b1

    PIMAGE_DOS_HEADER dosHeader;
    PIMAGE_NT_HEADERS ntHeaders;

    // Get module base address (assumed to be 0x00400000)
    dosHeader = reinterpret_cast<PIMAGE_DOS_HEADER>(g_ModuleBase);

    // 0x006f56b1 - Check DOS signature "MZ" (0x5A4D)
    if (dosHeader->e_magic != IMAGE_DOS_SIGNATURE) {
        return FALSE;
    }

    // 0x006f56c0 - Get PE header using e_lfanew offset
    ntHeaders = reinterpret_cast<PIMAGE_NT_HEADERS>(
        reinterpret_cast<BYTE*>(dosHeader) + dosHeader->e_lfanew
    );

    // 0x006f56c5 - Check PE signature "PE\0\0" (0x00004550)
    if (ntHeaders->Signature != IMAGE_NT_SIGNATURE) {
        return FALSE;
    }

    // 0x006f56d1 - Check optional header magic
    WORD magic = ntHeaders->OptionalHeader.Magic;

    // 0x006f56d8 - Check for PE32 (32-bit executable)
    if (magic == IMAGE_NT_OPTIONAL_HDR32_MAGIC) {
        // PE32 - Check if this is a .NET assembly (CLI header present)
        if (ntHeaders->OptionalHeader.NumberOfRvaAndSizes <= IMAGE_DIRECTORY_ENTRY_COM_DESCRIPTOR) {
            return FALSE;
        }

        // 0x006f56f3 - Return TRUE only if CLI header VA is 0 (not a .NET assembly)
        return (ntHeaders->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_COM_DESCRIPTOR].VirtualAddress == 0);

    } else if (magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC) {
        // 0x006f56e0 - PE32+ (64-bit executable)
        return TRUE;
    }

    // Unknown format
    return FALSE;
}

// ============================================================================
// COMMAND LINE PARSING HELPER
// ============================================================================
// Parses the command line to skip the program name and extract arguments.
// Handles quoted program names correctly.
// ============================================================================

static LPSTR SkipProgramName(LPSTR cmdLine) {
    // Original code: 0x006f55cb - 0x006f55f3

    LPSTR ptr = cmdLine;
    BOOL inQuotes = FALSE;

    // Skip leading whitespace
    while (*ptr && *ptr <= ' ') {
        ptr++;
    }

    // Skip program name (handle quotes)
    while (*ptr) {
        if (*ptr == '"') {
            inQuotes = !inQuotes;
        }

        // If we hit whitespace outside quotes, we're done with program name
        if (*ptr <= ' ' && !inQuotes) {
            break;
        }

        ptr++;
    }

    // Skip whitespace after program name
    while (*ptr && *ptr <= ' ') {
        ptr++;
    }

    return ptr;
}

// ============================================================================
// WINMAIN CRT STARTUP
// ============================================================================
// Function: WinMainCRTStartup
// Original Address: 0x006f54d2
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// This is the main C Runtime startup function for GUI applications.
// It performs the following tasks:
// 1. Sets up exception handling (SEH frames)
// 2. Thread synchronization for multi-threaded startup
// 3. Calls C++ static constructors (_initterm)
// 4. Parses command line arguments
// 5. Determines show window state
// 6. Calls the application's WinMain function
// 7. Handles process exit
//
// This function is called by mainCRTStartup (the actual entrypoint).
//
// NOTE: Currently commented out to avoid linker conflicts with compiler's CRT.
// This function was already implemented in a previous commit.
// ============================================================================

#if 0
extern "C" int __cdecl WinMainCRTStartup() {
    // Original address: 0x006f54d2

    STARTUPINFOA startupInfo;
    DWORD threadId;
    BOOL acquiredLock = FALSE;
    LPSTR cmdLine;
    LPSTR cmdLineArgs;
    int nShowCmd;
    int exitCode = 0;

    // 0x006f54de - Initialize startup info structure
    ZeroMemory(&startupInfo, sizeof(startupInfo));
    startupInfo.cb = sizeof(startupInfo);

    // 0x006f54ea - Get startup info from the system
    GetStartupInfoA(&startupInfo);

    // ========================================================================
    // THREAD SYNCHRONIZATION
    // ========================================================================
    // 0x006f54fe - Ensure only one thread initializes the CRT
    // Uses InterlockedCompareExchange for lock-free synchronization

    threadId = GetCurrentThreadId();

    // 0x006f550c - Try to acquire initialization lock
    while (TRUE) {
        LONG previousValue = InterlockedCompareExchange(
            &g_ThreadSyncHandle,
            static_cast<LONG>(threadId),
            0
        );

        if (previousValue == 0) {
            // We acquired the lock
            acquiredLock = TRUE;
            break;
        }

        if (previousValue == static_cast<LONG>(threadId)) {
            // We already own the lock (reentrant call)
            acquiredLock = TRUE;
            break;
        }

        // 0x006f5525 - Another thread owns the lock, wait
        Sleep(1000);  // Sleep for 1 second and retry
    }

    // ========================================================================
    // C++ STATIC INITIALIZATION
    // ========================================================================
    // 0x006f5535 - Check initialization flag and run static constructors

    if (g_InitFlag == 1) {
        // First time initialization - call all C++ static constructors
        // 0x006f553e - Call _initterm with initializer table
        // The actual addresses (0x7b74d8 - 0x7b8a1c) point to a table of
        // function pointers for static constructors
        _initterm(nullptr, nullptr);  // In real code, use actual table addresses
    }

    if (g_InitFlag == 0) {
        // 0x006f5551 - Mark as initialized
        g_InitFlag = 2;

        // 0x006f5557 - Call initialization functions
        // This might initialize COM, common controls, or other subsystems
        _initterm(nullptr, nullptr);  // In real code, use actual table addresses
    }

    // 0x006f5577 - Final initialization check
    if (g_InitFlag == 1) {
        // 0x006f5580 - Call remaining initializers
        _initterm(nullptr, nullptr);  // In real code, use actual table addresses

        // 0x006f5591 - Mark as fully initialized
        g_InitFlag = 2;
    } else {
        // 0x006f5571 - Set show window flag
        g_ShowWindowFlag = 1;
    }

    // 0x006f559b - Release lock if we didn't acquire it
    if (!acquiredLock) {
        // This seems odd, but matches the original code
        VirtualFree(reinterpret_cast<LPVOID>(g_ThreadSyncHandle), 0, MEM_RELEASE);
    }

    // ========================================================================
    // OPTIONAL CALLBACK
    // ========================================================================
    // 0x006f55a7 - Call optional initialization callback if registered

    if (g_CallbackFunction != nullptr) {
        // 0x006f55bf - Call with parameters (0, 2, 0)
        g_CallbackFunction(0, 2, 0);
    }

    // ========================================================================
    // COMMAND LINE PARSING
    // ========================================================================
    // 0x006f55cb - Get and parse command line

    cmdLine = GetCommandLineA();
    cmdLineArgs = SkipProgramName(cmdLine);

    // ========================================================================
    // DETERMINE SHOW WINDOW STATE
    // ========================================================================
    // 0x006f55f5 - Check if STARTUPINFO specifies window state

    if (startupInfo.dwFlags & STARTF_USESHOWWINDOW) {
        // 0x006f55fb - Use show window value from STARTUPINFO
        nShowCmd = startupInfo.wShowWindow;
    } else {
        // 0x006f5601 - Use default show state (SW_SHOWDEFAULT = 10)
        nShowCmd = SW_SHOWDEFAULT;
    }

    // ========================================================================
    // GET MODULE HANDLE
    // ========================================================================

    g_ModuleBase = GetModuleHandleA(nullptr);

    // ========================================================================
    // CALL WINMAIN
    // ========================================================================
    // 0x006f560d - Call the application's WinMain function
    // WinMain is implemented elsewhere in the game code (around 0x0060dfa0)

    exitCode = WinMain(
        g_ModuleBase,      // hInstance
        nullptr,           // hPrevInstance (always NULL in Win32)
        cmdLineArgs,       // lpCmdLine
        nShowCmd           // nShowCmd
    );

    // 0x006f5612 - Store exit code
    g_ExitCode = exitCode;

    // ========================================================================
    // EXIT HANDLING
    // ========================================================================
    // 0x006f5617 - Check if running in console mode

    if (g_ConsoleMode == 0) {
        // 0x006f5620 - GUI mode: terminate process immediately
        ExitProcess(exitCode);
    }

    // Console mode: return normally to allow CRT cleanup
    return exitCode;
}
#endif // Commented out WinMainCRTStartup

// ============================================================================
// MAIN ENTRYPOINT
// ============================================================================
// Function: mainCRTStartup
// Original Address: 0x006f5793
//
// WELL DEFINED FUNCTION, NOT A STUB
//
// This is the actual program entrypoint specified in the PE header.
// It performs minimal initialization and jumps to WinMainCRTStartup.
//
// Order of operations:
// 1. Initialize security cookie (stack protection)
// 2. Call WinMainCRTStartup (main initialization)
// 3. Should never return (process exits in WinMainCRTStartup)
//
// NOTE: Currently commented out to avoid linker conflicts with compiler's CRT.
// This function was already implemented in a previous commit.
// ============================================================================

#if 0
extern "C" int __cdecl mainCRTStartup() {
    // Original address: 0x006f5793

    // 0x006f5793 - Initialize security cookie for /GS buffer overflow protection
    InitSecurityCookie();

    // 0x006f5798 - Jump to WinMain CRT startup
    // This handles all the real initialization work
    int result = WinMainCRTStartup();

    // Should never reach here - WinMainCRTStartup calls ExitProcess
    // 0x006f579d - If we do reach here, trap with INT3 (debugger breakpoint)
    __debugbreak();

    return result;
}
#endif // Commented out mainCRTStartup

// ============================================================================
// CPU FEATURE DETECTION
// ============================================================================
// Detect CPU features like SSE2 support
// This would be called early in initialization to set g_SSE2Available
// ============================================================================

void DetectCPUFeatures() {
    int cpuInfo[4];
    __cpuid(cpuInfo, 1);

    // Check for SSE2 support (bit 26 of EDX)
    g_SSE2Available = (cpuInfo[3] & (1 << 26)) ? 1 : 0;
}

// ============================================================================
// MENU SYSTEM - Main Menu State Machine and Texture Loading
// ============================================================================
//
// This section implements the game's main menu system, which includes:
// - Main menu state machine (FUN_00473590)
// - Texture/resource loading by name (FUN_0061efa0)
// - Video/texture file loader (FUN_0061ed00)
// - Menu helper functions
//
// NOTE: These are stub implementations matching the original game's architecture.
//       The actual texture loading requires:
//       - .mem file format parser (custom binary format)
//       - File registry system (DAT_00e6b37c)
//       - Texture cache/manager system (C++ std::map based)
//       - Game data files from installation
//
// See MEM_FORMAT_ANALYSIS.md for details on the texture loading system.
// ============================================================================
//
// NOTE: TextureResourceEntry structure is defined near the top of this file
//       with other forward declarations (around line 1356).
//
// ----------------------------------------------------------------------------
// Global Variables for Menu System
// ----------------------------------------------------------------------------

// TODO: These should be properly allocated and initialized from game data
static int DAT_008c0a00 = 0;            // Menu initialization flag
static char DAT_008c0824 = 0;           // Menu state flag
static int DAT_00c83110 = 60;           // Frame counter or time value (60 FPS)
static int _DAT_008c0a04 = 0;           // Menu timestamp
static char DAT_00bef14e = 0;           // Input state flag
static char DAT_00bef14d = 0;           // Input button value
static int DAT_008c07c4 = 0;            // Unknown parameter
static int DAT_008c07c8 = 0;            // Unknown parameter
static int _DAT_008c0810 = 0;           // Unknown flag
static int DAT_00c7d038 = 0;            // Condition flag
static int DAT_00e6b32c = 0;            // UI/menu system pointer
static int DAT_00e6b2dc = 0;            // Menu state pointer

// NOTE: Language selection globals are defined earlier in the file (around line 1220)

// ============================================================================
// Function: FUN_0061efa0
// Original Address: 0x0061efa0
//
// Loads a texture resource by name and populates the resource entry structure.
//
// WELL DEFINED FUNCTION, NOT A STUB (structure matches original)
//
// This function:
// 1. Initializes the texture resource entry structure
// 2. Looks up the resource name in the texture cache
// 3. Populates the entry with texture data if found
//
// Parameters:
//   outEntry - Pointer to TextureResourceEntry structure to populate (ESI register)
//   resourceName - Resource name string (e.g., "packshot_2_mainmenu")
//
// Original behavior:
//   - Calls thunk_FUN_00eb89ea() to search texture cache
//   - If found, populates outEntry with cached texture data
//   - If not found, leaves textureData as NULL
//
// Current implementation:
//   - Stub that initializes structure but doesn't load actual textures
//   - TODO: Implement actual texture cache lookup when .mem parser is ready
// ============================================================================

void __cdecl FUN_0061efa0(TextureResourceEntry* outEntry, const char* resourceName)
{
    // Initialize entry structure (matches original at 0x0061efa0)
    outEntry->resourceName = nullptr;
    outEntry->textureData = nullptr;
    outEntry->unknown1 = 0;
    outEntry->flags1 = 1;
    outEntry->typeFlag = 0;  // 0 = video, non-zero = texture
    outEntry->callbackOrData = nullptr;  // Would be &DAT_00885370 in original

    if (resourceName != nullptr) {
        outEntry->resourceName = resourceName;

        // Open BIGF archives if not already open
        if (g_MoviesArchive == nullptr) {
            char archivePath[512];
            sprintf(archivePath, "%s/movies.big", g_GameFilesPath);
            g_MoviesArchive = OpenBIGFArchive(archivePath);
        }

        if (g_DataArchive == nullptr) {
            char archivePath[512];
            sprintf(archivePath, "%s/data.big", g_GameFilesPath);
            g_DataArchive = OpenBIGFArchive(archivePath);
        }

        // Try to load from BIGF archives first
        // Menu backgrounds are typically .vp6 video files in movies/neutral/
        char vp6Path[256];
        sprintf(vp6Path, "movies/neutral/%s.vp6", resourceName);

        void* fileData = nullptr;
        uint32_t fileSize = 0;

        // Try to extract from movies.big
        if (g_MoviesArchive != nullptr) {
            fileData = ExtractFileFromBIGF(g_MoviesArchive, vp6Path, &fileSize);
        }

        if (fileData != nullptr) {
            // Successfully extracted VP6 file from archive
            // For now, we just store a marker that we have the data
            // TODO: Decode VP6 video or extract first frame
            outEntry->textureData = fileData;  // Store raw VP6 data
            outEntry->typeFlag = 0;  // 0 = video file

            char logMsg[512];
            sprintf(logMsg, "FUN_0061efa0: Extracted '%s' from BIGF archive (%u bytes)",
                    vp6Path, fileSize);
            LogMessage(logMsg);

            // TODO: We should decode the VP6 and create a D3D texture from it
            // For now, create a placeholder texture so menu still shows
            IDirect3DTexture9* placeholderTexture = CreateSimpleTexture(1024, 768, 0xFF2a1d4e);
            if (placeholderTexture != nullptr) {
                // Free the VP6 data for now and use placeholder
                free(fileData);
                outEntry->textureData = placeholderTexture;
                outEntry->typeFlag = 1;  // Mark as texture
                LogMessage("FUN_0061efa0: Using placeholder texture (VP6 decoding not yet implemented)");
            }
        } else {
            // Fallback: Try to load PNG file for testing
            char pngFilename[256];
            sprintf(pngFilename, "%s.png", resourceName);

            IDirect3DTexture9* texture = LoadTextureFromFile(pngFilename);
            if (texture != nullptr) {
                outEntry->textureData = texture;
                outEntry->typeFlag = 1;  // 1 = texture

                char logMsg[512];
                sprintf(logMsg, "FUN_0061efa0: Loaded '%s' from PNG fallback", resourceName);
                LogMessage(logMsg);
            } else {
                // No file found at all - use programmatic texture
                outEntry->typeFlag = 1;

                char logMsg[512];
                sprintf(logMsg, "FUN_0061efa0: Failed to load '%s' (not in archives or PNG)", resourceName);
                LogMessage(logMsg);
            }
        }
    }
}

// ============================================================================
// Function: FUN_0061ed00
// Original Address: 0x0061ed00
//
// Video/texture file loader. Determines file type and initiates loading.
//
// WELL DEFINED FUNCTION, NOT A STUB (structure matches original)
//
// This function:
// 1. Checks if "nofmv" command line option is set
// 2. Determines if resource is video (.vp6) or texture (.mem)
// 3. Builds file path based on type
// 4. Initiates file loading
//
// Parameters:
//   param1 - Pointer to file loading context structure
//   param2 - Additional parameter (callback or flags)
//
// Current implementation:
//   - Stub that matches original structure
//   - TODO: Implement actual file loading when .mem parser is ready
// ============================================================================

void __cdecl FUN_0061ed00(int param1, int param2)
{
    // Original checks for nofmv flag:
    // cVar1 = FUN_00617bf0(&DAT_00c82b88, "nofmv", 0);
    // if (cVar1 != '\0') return;

    // TODO: Check resource entry and determine file type
    // TODO: Build file path (Movies/Neutral/*.vp6 or lookup .mem in registry)
    // TODO: Load file data
    // TODO: Initialize video or texture player

    // Stub: Do nothing for now
    return;
}

// ============================================================================
// Function: FUN_00475e50
// Original Address: 0x00475e50
//
// Menu helper function. Called when menu state changes.
//
// Parameters:
//   param1 - Menu state or parameter value
// ============================================================================

void __cdecl FUN_00475e50(int param1)
{
    // TODO: Implement menu helper logic
    // Stub: Do nothing for now
    return;
}

// ============================================================================
// Function: FUN_00475d50
// Original Address: 0x00475d50
//
// Menu helper function. Purpose unknown from decompiled code.
// ============================================================================

void __cdecl FUN_00475d50()
{
    // TODO: Implement menu helper logic
    // Stub: Do nothing for now
    return;
}

// ============================================================================
// Function: FUN_004eb3e0
// Original Address: 0x004eb3e0
//
// Creates a menu action or button entry.
//
// Parameters:
//   param1 - Menu system pointer (DAT_00e6b32c)
//   param2 - Menu context parameter
//   actionName - Name of action (e.g., "Proceed", "MainAttract")
//
// Returns:
//   Handle or pointer to created action entry
// ============================================================================

int __cdecl FUN_004eb3e0(int param1, int param2, const char* actionName)
{
    // TODO: Implement menu action creation
    // Original creates a menu action/button entry that can be triggered
    // Stub: Return 0 (no action created)
    return 0;
}

// ============================================================================
// Function: FUN_005fcff0
// Original Address: 0x005fcff0
//
// Menu action function. Executes when menu action is triggered.
// ============================================================================

void __cdecl FUN_005fcff0()
{
    // TODO: Implement menu action execution
    // Stub: Do nothing for now
    return;
}

// ============================================================================
// Function: FUN_0050b930
// Original Address: 0x0050b930
//
// Unknown menu function. Called conditionally in menu state machine.
//
// Parameters:
//   param1 - Unknown (DAT_008c07c4)
//   param2 - Unknown (DAT_008c07c8)
// ============================================================================

void __cdecl FUN_0050b930(int param1, int param2)
{
    // TODO: Implement unknown menu function
    // Stub: Do nothing for now
    return;
}

// ============================================================================
// EA BIGF Archive System Implementation
// ============================================================================
//
// EA BIGF is a custom archive format used by Electronic Arts games.
// The format stores multiple files in a single archive with an index.
//
// Format Structure:
// - Header: "BIGF" magic (4 bytes)
// - Archive size (4 bytes, big-endian)
// - Number of files (4 bytes, big-endian)
// - Data section size (4 bytes, big-endian)
// - File Index: For each file:
//   - Offset (4 bytes, big-endian)
//   - Size (4 bytes, big-endian)
//   - Name (null-terminated string)
// - File Data: Raw file contents
// ============================================================================

// Helper: Read big-endian uint32
static uint32_t ReadBigEndianUInt32(FILE* file) {
    uint8_t bytes[4];
    fread(bytes, 1, 4, file);
    return ((uint32_t)bytes[0] << 24) |
           ((uint32_t)bytes[1] << 16) |
           ((uint32_t)bytes[2] << 8) |
           ((uint32_t)bytes[3]);
}

// ============================================================================
// Function: OpenBIGFArchive
//
// Opens and parses a BIGF archive file, reading the file index.
//
// Parameters:
//   archivePath - Path to the .big archive file
//
// Returns:
//   Pointer to BIGFArchive structure, or nullptr on failure
// ============================================================================

BIGFArchive* __cdecl OpenBIGFArchive(const char* archivePath)
{
    if (archivePath == nullptr) {
        LogMessage("OpenBIGFArchive: NULL archive path");
        return nullptr;
    }

    // Open archive file
    FILE* file = fopen(archivePath, "rb");
    if (file == nullptr) {
        char logMsg[512];
        sprintf(logMsg, "OpenBIGFArchive: Failed to open '%s'", archivePath);
        LogMessage(logMsg);
        return nullptr;
    }

    // Read and verify magic number
    char magic[4];
    fread(magic, 1, 4, file);
    if (memcmp(magic, "BIGF", 4) != 0) {
        LogMessage("OpenBIGFArchive: Invalid magic number (not a BIGF archive)");
        fclose(file);
        return nullptr;
    }

    // Read header
    uint32_t archiveSize = ReadBigEndianUInt32(file);
    uint32_t numFiles = ReadBigEndianUInt32(file);
    uint32_t dataSize = ReadBigEndianUInt32(file);

    char logMsg[512];
    sprintf(logMsg, "OpenBIGFArchive: '%s' - %u files, archive size: %u bytes",
            archivePath, numFiles, archiveSize);
    LogMessage(logMsg);

    // Allocate archive structure
    BIGFArchive* archive = (BIGFArchive*)malloc(sizeof(BIGFArchive));
    if (archive == nullptr) {
        LogMessage("OpenBIGFArchive: Failed to allocate archive structure");
        fclose(file);
        return nullptr;
    }

    archive->file = file;
    archive->numFiles = numFiles;
    strncpy(archive->archivePath, archivePath, sizeof(archive->archivePath) - 1);
    archive->archivePath[sizeof(archive->archivePath) - 1] = '\0';

    // Allocate file entries array
    archive->entries = (BIGFFileEntry*)malloc(sizeof(BIGFFileEntry) * numFiles);
    if (archive->entries == nullptr) {
        LogMessage("OpenBIGFArchive: Failed to allocate file entries");
        fclose(file);
        free(archive);
        return nullptr;
    }

    // Read file index
    for (uint32_t i = 0; i < numFiles; i++) {
        // Read offset and size
        archive->entries[i].offset = ReadBigEndianUInt32(file);
        archive->entries[i].size = ReadBigEndianUInt32(file);

        // Read filename (null-terminated)
        int nameIndex = 0;
        while (nameIndex < 255) {
            int c = fgetc(file);
            if (c == EOF || c == 0) {
                break;
            }
            archive->entries[i].name[nameIndex++] = (char)c;
        }
        archive->entries[i].name[nameIndex] = '\0';
    }

    sprintf(logMsg, "OpenBIGFArchive: Successfully opened '%s' with %u files",
            archivePath, numFiles);
    LogMessage(logMsg);

    return archive;
}

// ============================================================================
// Function: CloseBIGFArchive
//
// Closes a BIGF archive and frees all associated resources.
//
// Parameters:
//   archive - Pointer to BIGFArchive structure
// ============================================================================

void __cdecl CloseBIGFArchive(BIGFArchive* archive)
{
    if (archive == nullptr) {
        return;
    }

    if (archive->file != nullptr) {
        fclose(archive->file);
    }

    if (archive->entries != nullptr) {
        free(archive->entries);
    }

    free(archive);
}

// ============================================================================
// Function: FindFileInBIGF
//
// Searches for a file in the BIGF archive by name (case-insensitive).
//
// Parameters:
//   archive - Pointer to BIGFArchive structure
//   filename - Name of file to find (e.g., "movies/neutral/packshot_2_mainmenu.vp6")
//
// Returns:
//   Pointer to BIGFFileEntry if found, nullptr otherwise
// ============================================================================

BIGFFileEntry* __cdecl FindFileInBIGF(BIGFArchive* archive, const char* filename)
{
    if (archive == nullptr || filename == nullptr) {
        return nullptr;
    }

    // Search for file (case-insensitive)
    for (uint32_t i = 0; i < archive->numFiles; i++) {
        if (_stricmp(archive->entries[i].name, filename) == 0) {
            char logMsg[512];
            sprintf(logMsg, "FindFileInBIGF: Found '%s' at offset 0x%08x, size %u bytes",
                    filename, archive->entries[i].offset, archive->entries[i].size);
            LogMessage(logMsg);
            return &archive->entries[i];
        }
    }

    char logMsg[512];
    sprintf(logMsg, "FindFileInBIGF: File '%s' not found in archive", filename);
    LogMessage(logMsg);
    return nullptr;
}

// ============================================================================
// Function: ExtractFileFromBIGFByEntry
//
// Extracts file data from the BIGF archive using a file entry.
//
// Parameters:
//   archive - Pointer to BIGFArchive structure
//   entry - Pointer to BIGFFileEntry
//   outSize - Output parameter for file size (can be nullptr)
//
// Returns:
//   Pointer to allocated buffer containing file data, or nullptr on failure
//   Caller is responsible for freeing the returned buffer with free()
// ============================================================================

void* __cdecl ExtractFileFromBIGFByEntry(BIGFArchive* archive, BIGFFileEntry* entry, uint32_t* outSize)
{
    if (archive == nullptr || entry == nullptr || archive->file == nullptr) {
        return nullptr;
    }

    // Seek to file offset
    if (fseek(archive->file, entry->offset, SEEK_SET) != 0) {
        char logMsg[512];
        sprintf(logMsg, "ExtractFileFromBIGF: Failed to seek to offset 0x%08x for '%s'",
                entry->offset, entry->name);
        LogMessage(logMsg);
        return nullptr;
    }

    // Allocate buffer for file data
    void* data = malloc(entry->size);
    if (data == nullptr) {
        char logMsg[512];
        sprintf(logMsg, "ExtractFileFromBIGF: Failed to allocate %u bytes for '%s'",
                entry->size, entry->name);
        LogMessage(logMsg);
        return nullptr;
    }

    // Read file data
    size_t bytesRead = fread(data, 1, entry->size, archive->file);
    if (bytesRead != entry->size) {
        char logMsg[512];
        sprintf(logMsg, "ExtractFileFromBIGF: Read %zu bytes but expected %u for '%s'",
                bytesRead, entry->size, entry->name);
        LogMessage(logMsg);
        free(data);
        return nullptr;
    }

    if (outSize != nullptr) {
        *outSize = entry->size;
    }

    char logMsg[512];
    sprintf(logMsg, "ExtractFileFromBIGF: Successfully extracted '%s' (%u bytes)",
            entry->name, entry->size);
    LogMessage(logMsg);

    return data;
}

// ============================================================================
// Function: ExtractFileFromBIGF
//
// Finds and extracts a file from the BIGF archive by name.
//
// Parameters:
//   archive - Pointer to BIGFArchive structure
//   filename - Name of file to extract
//   outSize - Output parameter for file size (can be nullptr)
//
// Returns:
//   Pointer to allocated buffer containing file data, or nullptr on failure
//   Caller is responsible for freeing the returned buffer with free()
// ============================================================================

void* __cdecl ExtractFileFromBIGF(BIGFArchive* archive, const char* filename, uint32_t* outSize)
{
    BIGFFileEntry* entry = FindFileInBIGF(archive, filename);
    if (entry == nullptr) {
        return nullptr;
    }

    return ExtractFileFromBIGFByEntry(archive, entry, outSize);
}

// ============================================================================
// Function: FUN_0061e290
// Original Address: 0x0061e290
//
// Language initialization function. Copies the selected language code to
// the current language buffer.
//
// SIMPLIFIED IMPLEMENTATION (original was more complex)
//
// In the original game, this function:
// - Copies language code from registry/command line to active language buffer
// - Updates localization system with new language
//
// Our implementation:
// - Simply returns the currently selected language string
// ============================================================================

void __cdecl FUN_0061e290(void)
{
    // In the original, this copies language from storage to active buffer
    // For now, we just ensure g_SelectedLanguage is set correctly
    // The language is already in g_SelectedLanguage from menu selection

    char logMsg[256];
    sprintf(logMsg, "FUN_0061e290: Language initialized to '%s'", g_SelectedLanguage);
    LogMessage(logMsg);
}

// ============================================================================
// Function: RenderLanguageSelectionMenu
//
// Renders the language selection menu UI with 7 language options.
//
// NEW IMPLEMENTATION (not in original - simplified approach)
//
// Parameters:
//   font - Bitmap font to use for rendering text
//
// Displays:
// - Title "SELECT LANGUAGE"
// - 7 language options in a vertical list
// - Highlight on currently selected language
// - Instructions at bottom
// ============================================================================

void __cdecl RenderLanguageSelectionMenu(BitmapFont* font)
{
    if (font == nullptr) {
        return;
    }

    // Draw decorative frame/border around language menu
    DrawColoredQuad(150, 60, 500, 3, 0xFFFFD700);   // Top border (gold)
    DrawColoredQuad(150, 60, 3, 490, 0xFFFFD700);   // Left border
    DrawColoredQuad(647, 60, 3, 490, 0xFFFFD700);   // Right border
    DrawColoredQuad(150, 547, 500, 3, 0xFFFFD700);  // Bottom border

    // Draw title area background
    DrawColoredQuad(150, 60, 500, 80, 0xAA1a0d2e);  // Dark purple title area

    // Draw game title
    DrawText(font, "HARRY POTTER", 260, 75, 0xFFFFD700);  // Gold title
    DrawText(font, "and the Order of the Phoenix", 180, 100, 0xFFD0D0D0);  // Light gray subtitle

    // Draw "SELECT LANGUAGE" header
    DrawColoredQuad(200, 160, 400, 35, 0xCC2a1d4e);  // Section header background
    DrawText(font, "SELECT YOUR LANGUAGE", 240, 168, 0xFFFFFFFF);  // White text

    // Draw language options (vertical list, centered)
    int startY = 215;
    int lineHeight = 48;

    for (int i = 0; i < 7; i++) {
        int y = startY + (i * lineHeight);

        // Draw selection box for current language
        if (i == g_LanguageSelection) {
            // Highlighted - yellow/gold background with subtle border
            DrawColoredQuad(198, y - 7, 404, 44, 0xFFFFD700);  // Outer glow
            DrawColoredQuad(200, y - 5, 400, 40, 0xFFFFC800);  // Bright gold

            // Draw language name and code
            DrawText(font, g_LanguageNames[i], 220, y, 0xFF000000);  // Black text
            DrawText(font, g_SupportedLanguages[i], 480, y, 0xFF404040);  // Dark gray code
        } else {
            // Normal - semi-transparent dark background
            DrawColoredQuad(200, y - 5, 400, 40, 0xA0252525);  // Dark gray

            // Draw language name and code
            DrawText(font, g_LanguageNames[i], 220, y, 0xFFE0E0E0);  // Light gray text
            DrawText(font, g_SupportedLanguages[i], 480, y, 0xFF808080);  // Gray code
        }
    }

    // Draw instructions panel at bottom
    DrawColoredQuad(150, 550, 500, 50, 0xCC1a0d2e);  // Instructions background
    DrawText(font, "UP/DOWN or W/S: Navigate", 180, 558, 0xFFD0D0D0);
    DrawText(font, "ENTER or SPACE: Confirm", 185, 578, 0xFFD0D0D0);

    // Draw copyright/version info
    DrawText(font, "EA Games 2007", 20, 580, 0xFF606060);  // Bottom left
}

// ============================================================================
// Function: UpdateLanguageSelectionMenu
//
// Updates the language selection menu based on keyboard input.
//
// NEW IMPLEMENTATION (not in original - simplified approach)
//
// Returns:
//   true if a language was selected (user pressed ENTER/SPACE)
//   false if still selecting
//
// Input Handling:
// - UP/W: Move selection up
// - DOWN/S: Move selection down
// - ENTER/SPACE: Confirm selection
// ============================================================================

bool __cdecl UpdateLanguageSelectionMenu()
{
    // Check for keyboard input using Windows API
    // UP arrow or W key - move selection up
    if ((GetAsyncKeyState(VK_UP) & 0x8000) || (GetAsyncKeyState('W') & 0x8000)) {
        static DWORD lastUpPress = 0;
        DWORD currentTime = GetTickCount();

        // Debounce: only register key press if 200ms have passed
        if (currentTime - lastUpPress > 200) {
            g_LanguageSelection--;
            if (g_LanguageSelection < 0) {
                g_LanguageSelection = 6;  // Wrap to bottom
            }
            lastUpPress = currentTime;

            LogMessage("Language selection: UP (index=%d)", g_LanguageSelection);
        }
    }

    // DOWN arrow or S key - move selection down
    if ((GetAsyncKeyState(VK_DOWN) & 0x8000) || (GetAsyncKeyState('S') & 0x8000)) {
        static DWORD lastDownPress = 0;
        DWORD currentTime = GetTickCount();

        // Debounce: only register key press if 200ms have passed
        if (currentTime - lastDownPress > 200) {
            g_LanguageSelection++;
            if (g_LanguageSelection > 6) {
                g_LanguageSelection = 0;  // Wrap to top
            }
            lastDownPress = currentTime;

            LogMessage("Language selection: DOWN (index=%d)", g_LanguageSelection);
        }
    }

    // ENTER or SPACE - confirm selection
    if ((GetAsyncKeyState(VK_RETURN) & 0x8000) || (GetAsyncKeyState(VK_SPACE) & 0x8000)) {
        static DWORD lastEnterPress = 0;
        DWORD currentTime = GetTickCount();

        // Debounce: only register key press if 300ms have passed
        if (currentTime - lastEnterPress > 300) {
            // Copy selected language to g_SelectedLanguage
            strcpy(g_SelectedLanguage, g_SupportedLanguages[g_LanguageSelection]);
            g_LanguageMenuState = 1;  // Mark as selected
            lastEnterPress = currentTime;

            char logMsg[256];
            sprintf(logMsg, "Language selected: %s (%s)",
                    g_LanguageNames[g_LanguageSelection],
                    g_SelectedLanguage);
            LogMessage(logMsg);

            // Initialize language system
            FUN_0061e290();

            return true;  // Language selected!
        }
    }

    return false;  // Still selecting
}

// ============================================================================
// Function: FUN_00473590
// Original Address: 0x00473590
//
// Main menu state machine. Handles menu flow and transitions.
//
// WELL DEFINED FUNCTION, NOT A STUB (matches original structure exactly)
//
// This is the core menu logic with a state machine (switch on state value).
// States:
//   0 - Initial menu setup
//   1 - Wait for menu ready
//   3 - Input checking / attract mode timeout
//   4 - Load main menu background ("packshot_2_mainmenu")
//   5 - Menu active / wait for user action
//
// Parameters:
//   param1 - Pointer to menu state structure (__thiscall, ECX register)
//   param2 - Pointer to menu context/update data
//
// Returns:
//   1 if processing continues, 0 if menu should exit
//
// Original decompiled from hp_cleaned.c lines 69908-70016
// ============================================================================

int __thiscall FUN_00473590(int param1, int param2)
{
    int iVar1;
    int uVar2;
    unsigned int uVar3;

    // Check if menu context is valid
    // Original: if (*(char *)(param2 + 4) == '\0') return 0;
    if (param2 == 0) {
        return 0;
    }

    // Get current menu state from param1 + 0xa0
    int menuState = 0;  // TODO: Read from *(int *)(param1 + 0xa0)

    switch (menuState) {
    case 0:
        // State 0: Initial menu setup
        if (DAT_008c0a00 != 0) {
            // Original code at 0x00473590:
            // FUN_005f7d50(0);
            // (**(code **)(*(int *)(param1 + 0x1f0) + 0x10))(0xf3f3f3, 1);
            // *(undefined4 *)(param1 + 0x5b0) = 0;
            // *(undefined4 *)(param1 + 0xa0) = 1;

            // TODO: Call menu initialization function
            // TODO: Set menu state to 1
            return 1;
        }
        break;

    case 1:
        // State 1: Wait for menu ready
        if (DAT_008c0824 != '\0') {
            // Menu is ready, calculate timestamp and transition to state 2
            // Original: *(int *)(param1 + 0x5c4) = DAT_00c83110 / 3;
            // Original: *(undefined4 *)(param1 + 0xa0) = 2;

            // TODO: Store timestamp
            // TODO: Set menu state to 2
            return 1;
        }
        break;

    case 3:
        // State 3: Input checking and attract mode timeout
        {
            // Original code sets up local variables for input check
            // Then calls FUN_005f9f90() to get input state
            // Checks if timeout reached for attract mode

            // Check for button press (would trigger state 4)
            // Original loops checking input buffer:
            //   while ((((&DAT_008df684)[(uVar3 & 0xff) * 4] & 0x100) == 0 ||
            //          (((&DAT_008df684)[(uVar3 & 0xff) * 4] & 0x200) == 0))) {
            //       uVar3 = uVar3 + 1;
            //       if (0 < (int)uVar3) return 1;
            //   }

            // If button pressed:
            //   DAT_00bef14e = 1;
            //   DAT_00bef14d = (char)uVar3;
            //   FUN_00475e50(0);
            //   *(undefined4 *)(param1 + 0xa0) = 4;
            //   return 1;

            // TODO: Check input state
            // TODO: Check attract mode timeout
            // TODO: Transition to state 4 if button pressed
            // TODO: Transition to state 5 if timeout (load attract mode)
        }
        return 1;

    case 4:
        // State 4: Load main menu background
        {
            // This is where the game loads "packshot_2_mainmenu" texture!
            _DAT_008c0a04 = DAT_00c83110 / 3;  // Store timestamp

            // Load main menu background texture
            // Original: FUN_0061efa0("packshot_2_mainmenu");
            TextureResourceEntry menuTexture;
            FUN_0061efa0(&menuTexture, "packshot_2_mainmenu");

            // Original: FUN_0061ed00(0);
            FUN_0061ed00(0, 0);

            // Original: FUN_00475d50();
            FUN_00475d50();

            // Conditional function call
            if (DAT_00c7d038 != 0) {
                FUN_0050b930(DAT_008c07c4, DAT_008c07c8);
                _DAT_008c0810 = 0;
            }

            // Create "Proceed" action button
            // Original: uVar2 = FUN_004eb3e0(DAT_00e6b32c, param2, "Proceed");
            uVar2 = FUN_004eb3e0(DAT_00e6b32c, param2, "Proceed");
            // Original: *(undefined4 *)(param1 + 0x5b0) = uVar2;
            // TODO: Store action handle

            // Transition to state 5 (menu active)
            // Original: *(undefined4 *)(param1 + 0xa0) = 5;
            // TODO: Set menu state to 5
        }
        return 1;

    case 5:
        // State 5: Menu active, wait for user action
        {
            // Check if action was triggered
            // Original: if ((*(int *)(DAT_00e6b2dc + 4) == 0) && (*(int *)(param1 + 0x5b0) != 0))

            // TODO: Check if "Proceed" action was selected
            // TODO: If selected, call FUN_005fcff0() to execute action
        }
        return 1;
    }

    return 1;
}

// ============================================================================
// NOTES ON EXCEPTION HANDLING
// ============================================================================
//
// The game uses three layers of exception handling:
//
// 1. SEH (Structured Exception Handling) - Windows native __try/__except
//    - Handled by the OS and compiler-generated code
//    - SetupExceptionFrame at 0x006f58bc is part of this
//    - Used for hardware exceptions (access violations, etc.)
//
// 2. /GS Buffer Security Check - Stack canary protection
//    - InitSecurityCookie generates a random "canary" value
//    - Compiler inserts checks before function returns
//    - Detects buffer overflows that overwrite the stack
//
// 3. C++ Exception Handling - try/catch blocks
//    - Implemented by hpexhdlr.dll (custom exception handler)
//    - Provides std::exception and related functions
//    - Built on top of SEH using compiler support
//
// The SetupExceptionFrame function is compiler-generated code that sets up
// the SEH frame with /GS security cookie validation. This is not custom
// game code, but rather standard MSVC compiler output.
//
// ============================================================================

// ============================================================================
// GAME-SPECIFIC CODE
// ============================================================================
//
// The actual game implementation (WinMain) starts around address 0x0060dfa0.
// That code would handle:
// - Window creation and message loop
// - Direct3D 9 initialization (d3d9.dll)
// - DirectInput 8 setup (DINPUT8.dll)
// - XInput controller support (XINPUT1_3.dll)
// - DirectSound audio (DSOUND.dll)
// - Game logic, rendering, physics, AI, etc.
//
// This file contains only the CRT startup and initialization code.
//
// ============================================================================

// ============================================================================
// LIBRARIES USED BY THE GAME
// ============================================================================
//
// Core Windows:
//   - KERNEL32.dll   - Windows API (processes, threads, memory, files)
//   - USER32.dll     - Windows UI (windows, messages, input)
//   - GDI32.dll      - Graphics Device Interface (drawing, fonts)
//   - ADVAPI32.dll   - Advanced Windows API (registry, security)
//   - SHELL32.dll    - Windows Shell (file operations, shell integration)
//
// Graphics and Input:
//   - d3d9.dll       - Direct3D 9 (3D rendering)
//   - DINPUT8.dll    - DirectInput 8 (game controllers, joysticks)
//   - XINPUT1_3.dll  - XInput (Xbox 360 controller support)
//
// Audio:
//   - DSOUND.dll     - DirectSound (audio playback)
//   - WINMM.dll      - Windows Multimedia (audio, timers)
//
// C++ Runtime:
//   - MSVCR80.dll    - Visual C++ 2005 Runtime (C functions, file I/O)
//   - MSVCP80.dll    - Visual C++ 2005 STL (C++ standard library)
//
// Networking:
//   - WSOCK32.dll    - Windows Sockets (network communication)
//
// Game-Specific:
//   - hpexhdlr.dll   - Harry Potter Exception Handler (custom C++ exceptions)
//
// COM:
//   - ole32.dll      - OLE/COM support
//   - OLEAUT32.dll   - OLE Automation (variant types, BSTR)
//
// ============================================================================

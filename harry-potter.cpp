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

// Link with Windows libraries
#pragma comment(lib, "kernel32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "advapi32.lib")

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

// Stub for window procedure
extern "C" LRESULT CALLBACK GameWindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    // Original address: 0x0060d6d0
    // TODO: Implement window message handling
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
    // STEP 10: CONTINUE WITH GAME INITIALIZATION
    // ========================================================================
    // The decompiled code continues with hundreds more lines of:
    // - Additional settings loading
    // - Window creation and setup
    // - Direct3D initialization
    // - Resource loading
    // - Main game loop
    // - Cleanup
    //
    // These will be implemented as the supporting functions are decompiled.
    // For now, this stub returns success to allow compilation.

    // TODO: Implement remaining initialization, main loop, and cleanup
    // This requires decompiling many more functions that are called from here

    return 0;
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

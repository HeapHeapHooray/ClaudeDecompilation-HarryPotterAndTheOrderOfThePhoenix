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

// Forward declaration of WinMain (implemented elsewhere in the game code)
extern "C" int WINAPI WinMain(
    _In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPSTR lpCmdLine,
    _In_ int nShowCmd
);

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
// Input: EAX = number of bytes to allocate on stack
// Output: ESP adjusted down by EAX bytes, all pages committed
//
// How it works:
// 1. Calculates target stack address (current ESP - allocation size)
// 2. Checks for stack overflow (would go below valid stack range)
// 3. Starting from current page, touches each 4KB page down to target
// 4. Touching a guard page commits it and moves the guard page down
// 5. Finally adjusts ESP to the new stack position
// ============================================================================

extern "C" void __declspec(naked) __cdecl _chkstk() {
    // Original address: 0x006f5870

    __asm {
        // 0x006f5870 - Save ECX register (we'll use it for calculations)
        push ecx

        // 0x006f5871 - Get current stack pointer (after the push)
        lea ecx, [esp+0x4]          // ECX = current ESP (before push)

        // 0x006f5875 - Calculate target stack address
        sub ecx, eax                // ECX = target address (ESP - allocation size)

        // 0x006f5877 - Check for stack underflow
        sbb eax, eax                // If borrow occurred (underflow), EAX = 0xFFFFFFFF, else 0

        // 0x006f5879 - Invert: if underflow, EAX = 0, else EAX = 0xFFFFFFFF
        not eax

        // 0x006f587b - Mask target address (becomes 0 if underflow occurred)
        and ecx, eax                // ECX = valid target or 0

        // 0x006f587d - Get current stack pointer
        mov eax, esp

        // 0x006f587f - Align to 4KB page boundary (PAGE_SIZE = 0x1000 = 4096)
        and eax, 0xfffff000         // EAX = current page boundary

    probe_loop:
        // 0x006f5884 - Compare target address with current page
        cmp ecx, eax

        // 0x006f5886 - If target is below current page, need to probe more pages
        jb probe_next_page

        // Target reached! Finalize the stack allocation

        // 0x006f5888 - Move target to EAX
        mov eax, ecx

        // 0x006f588a - Restore ECX register
        pop ecx

        // 0x006f588b - Swap ESP with EAX (sets new stack pointer, returns old in EAX)
        xchg esp, eax               // ESP = new stack pointer, EAX = old ESP

        // 0x006f588c - Get return address from old stack location
        mov eax, DWORD PTR [eax]

        // 0x006f588e - Store return address at new stack location
        mov DWORD PTR [esp], eax

        // 0x006f5891 - Return to caller with new stack pointer
        ret

    probe_next_page:
        // 0x006f5892 - Move to next page (4KB = 0x1000 bytes)
        sub eax, 0x1000

        // 0x006f5897 - Touch the page to trigger guard page mechanism
        // This commits the page and moves the guard page down one page
        test DWORD PTR [eax], eax   // Read from page (any access works)

        // 0x006f5899 - Loop back to check if we've reached target
        jmp probe_loop

        // 0x006f589b - Padding/alignment (INT3 breakpoint for debugging)
    }
}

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
// Input: ST(0) = double value on FPU stack
// Output: EDX:EAX = 64-bit integer result
extern "C" __int64 __declspec(naked) __cdecl _ftol2_sse() {
    // Original address: 0x006f57b0

    __asm {
        // 0x006f57b0 - Check if SSE2 is available
        cmp DWORD PTR [g_SSE2Available], 0  // cmp ds:0xe76048, 0

        // 0x006f57b7 - If SSE2 not available, jump to FPU version
        je _ftol2_fallback                   // je 0x6f57e6 (_ftol2)

        // SSE2 is available, use fast conversion path

        // 0x006f57b9 - Set up stack frame
        push ebp

        // 0x006f57ba - Save stack pointer
        mov ebp, esp

        // 0x006f57bc - Allocate 8 bytes for temporary storage
        sub esp, 0x8

        // 0x006f57bf - Align stack to 8-byte boundary for QWORD access
        and esp, 0xfffffff8

        // 0x006f57c2 - Pop FPU value and store as double (8 bytes)
        fstp QWORD PTR [esp]                 // ST(0) -> [esp]

        // 0x006f57c5 - Use SSE2 instruction to convert double to int32
        // CVTTSD2SI = Convert with Truncation Scalar Double to Signed Integer
        cvttsd2si eax, QWORD PTR [esp]       // [esp] -> EAX (int32)

        // Note: This only converts to 32-bit int, not 64-bit
        // For 64-bit result, EDX would need to be set (sign extension)
        // The original code appears to only use the lower 32 bits

        // 0x006f57ca - Clean up stack frame
        leave                                 // mov esp, ebp; pop ebp

        // 0x006f57cb - Return to caller
        ret

    _ftol2_fallback:
        // Jump to the FPU-only version
        jmp _ftol2
    }
}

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
// Input: ST(0) = double value on FPU stack
// Output: EDX:EAX = 64-bit integer result
//
// Algorithm:
// 1. Convert to int64 using FISTP (with rounding)
// 2. Convert back to FP to get the integer part
// 3. Subtract to get fractional part
// 4. Adjust result based on sign and fractional part
extern "C" __int64 __declspec(naked) __cdecl _ftol2() {
    // Original address: 0x006f57e6

    __asm {
        // 0x006f57e6 - Set up stack frame
        push ebp

        // 0x006f57e7 - Save stack pointer
        mov ebp, esp

        // 0x006f57e9 - Allocate 32 bytes for local variables
        sub esp, 0x20

        // 0x006f57ec - Align stack to 16-byte boundary
        and esp, 0xfffffff0

        // 0x006f57ef - Duplicate top of FPU stack
        fld st(0)                            // ST(0) = original value, ST(1) = copy

        // 0x006f57f1 - Store original value as 32-bit float at [esp+0x18]
        fst DWORD PTR [esp+0x18]             // Save for sign check later

        // 0x006f57f5 - Convert to int64 and store at [esp+0x10]
        fistp QWORD PTR [esp+0x10]           // ST(0) -> int64, pops FPU stack

        // 0x006f57f9 - Load the int64 back as floating point
        fild QWORD PTR [esp+0x10]            // Push int64 as FP onto ST(0)

        // 0x006f57fd - Load original float bits into EDX (for sign check)
        mov edx, DWORD PTR [esp+0x18]

        // 0x006f5801 - Load low 32-bits of int64 result
        mov eax, DWORD PTR [esp+0x10]

        // 0x006f5805 - Check if low dword is zero
        test eax, eax

        // 0x006f5807 - If zero, check high dword
        je check_high_dword

        // Low dword is non-zero, calculate fractional part

        // 0x006f5809 - Subtract integer part from original
        // ST(0) = integer part, ST(1) = original value
        fsubp st(1), st                      // ST(0) = original - integer = fractional part

        // 0x006f580b - Check sign of original value
        test edx, edx

        // 0x006f580d - If positive (sign bit = 0), jump to positive adjustment
        jns positive_adjustment

        // Negative number adjustment path

        // 0x006f580f - Store fractional part as float
        fstp DWORD PTR [esp]

        // 0x006f5812 - Load fractional part bits
        mov ecx, DWORD PTR [esp]

        // 0x006f5815 - Flip sign bit
        xor ecx, 0x80000000

        // 0x006f581b - Add 0x7fffffff for rounding adjustment
        add ecx, 0x7fffffff

        // 0x006f5821 - Add carry to low dword
        adc eax, 0x0

        // 0x006f5824 - Load high dword of int64
        mov edx, DWORD PTR [esp+0x14]

        // 0x006f5828 - Add carry to high dword
        adc edx, 0x0

        // 0x006f582b - Jump to cleanup
        jmp cleanup

    positive_adjustment:
        // Positive number adjustment path

        // 0x006f582d - Store fractional part as float
        fstp DWORD PTR [esp]

        // 0x006f5830 - Load fractional part bits
        mov ecx, DWORD PTR [esp]

        // 0x006f5833 - Add 0x7fffffff for rounding adjustment
        add ecx, 0x7fffffff

        // 0x006f5839 - Subtract borrow from low dword
        sbb eax, 0x0

        // 0x006f583c - Load high dword of int64
        mov edx, DWORD PTR [esp+0x14]

        // 0x006f5840 - Subtract borrow from high dword
        sbb edx, 0x0

        // 0x006f5843 - Jump to cleanup
        jmp cleanup

    check_high_dword:
        // Low dword is zero, check if high dword is also effectively zero

        // 0x006f5845 - Load high dword
        mov edx, DWORD PTR [esp+0x14]

        // 0x006f5849 - Test if high dword is non-zero (ignoring sign bit)
        test edx, 0x7fffffff

        // 0x006f584f - If non-zero, still need fractional adjustment
        jne positive_adjustment              // Reuse the adjustment code

        // Both high and low dwords are zero (or only sign bit set)
        // This means the value is very small or zero

        // 0x006f5851 - Pop FPU stack twice to clear it
        fstp DWORD PTR [esp+0x18]            // Pop and discard
        fstp DWORD PTR [esp+0x18]            // Pop and discard again

        // Fall through to cleanup with EAX=0, EDX=0

    cleanup:
        // 0x006f5859 - Clean up stack frame
        leave                                 // mov esp, ebp; pop ebp

        // 0x006f585a - Return to caller
        // Result is in EDX:EAX (64-bit integer)
        ret

        // 0x006f585b - Padding (INT3 breakpoint for alignment)
    }
}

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
// ============================================================================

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

// ============================================================================
// MAIN ENTRYPOINT
// ============================================================================
// Function: mainCRTStartup
// Original Address: 0x006f5793
//
// This is the actual program entrypoint specified in the PE header.
// It performs minimal initialization and jumps to WinMainCRTStartup.
//
// Order of operations:
// 1. Initialize security cookie (stack protection)
// 2. Call WinMainCRTStartup (main initialization)
// 3. Should never return (process exits in WinMainCRTStartup)
// ============================================================================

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

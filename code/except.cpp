/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                     $Archive:: /Commando/Code/wwlib/Except.cpp                             $*
 *                                                                                             *
 *                      $Author:: Steve_t                                                     $*
 *                                                                                             *
 *                     $Modtime:: 2/07/02 12:28p                                              $*
 *                                                                                             *
 *                    $Revision:: 14                                                          $*
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *                                                                                             *
 * Exception_Proc -- Windows dialog callback for the exception dialog                          *
 * Exception_Dialog -- Brings up the exception options dialog.                                 *
 * Add_Txt -- Add the given text to the machine state dump buffer.                             *
 * Dump_Exception_Info -- Dump machine state information into a buffer                         *
 * Exception_Handler -- Exception handler filter function                                      *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"

#include "except.h"

// The subsystem is Windows only; other platforms get the inert stubs at the end of the file.
#if defined(_WIN32)

#include "autotest.h"
#include "dbgprint.h"
#include "globals.h"
#include "goptions.h"
#include "hangwatch.h"
#include "misc.h"
#include "stallcapture.h"
#include "waitonce.h"
#include "resource.h"
#include "version.h"
#include "win.h"
#include "winehost.h"

#include <commctrl.h>
#include <dbghelp.h>
#include <psapi.h>
#include <tlhelp32.h>

#include <atomic>
#include <cmath>
#include <csignal>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <eh.h>
#include <exception>

#define MS_VC_THREAD_NAME_EXCEPTION			0x406D1388
#define MS_CPP_EXCEPTION					0xE06D7363

#define EXCEPTION_REPORT_SIZE				0x20000
#define EXCEPTION_SCRATCH_SIZE				2048
#define NUM_CODE_BYTES 32
#define MAX_STACK_DUMP						512
#define MAX_FRAME_DEPTH						128
#define MAX_MODULE_COUNT					256
#define EXCEPTION_STACK_GUARANTEE			(64 * 1024)
#define DUMPER_TIMEOUT_MS					60000
#define LOG_TAIL_BYTES						(256 * 1024)
#define EXCEPTION_FOLDER_DAYS				30

#if defined(_M_X64)

#define MACHINE_TYPE						IMAGE_FILE_MACHINE_AMD64
#define ADDRESS_FORMAT						"%016IX"
#define ADDRESS_UNREADABLE					"????????????????"

static DWORD_PTR Instruction_Pointer(CONTEXT const * context)
{
	return((DWORD_PTR)context->Rip);
}

static DWORD_PTR Stack_Pointer(CONTEXT const * context)
{
	return((DWORD_PTR)context->Rsp);
}

static DWORD_PTR Frame_Pointer(CONTEXT const * context)
{
	return((DWORD_PTR)context->Rbp);
}

#endif

// DbgHelp is not reentrant, and it is also the part of the report most likely to fault on a
// corrupt stack. Everything that enters it, MiniDumpWriteDump included, holds this.
//
// Lock order for the whole subsystem is the lock free entry gates, then this. Nothing on the
// exception path may take a lock owned by a game subsystem or by the logger, because the
// thread holding it may be the one that just crashed.
static CRITICAL_SECTION DbgHelpLock;
static bool DbgHelpLockReady = false;

// The symbol handler is prepared during installation rather than on demand, so that a crash
// never has to take the loader lock. Until that finishes the filter has to report without it,
// including when the fault happened inside the preparation itself.
enum class SymbolStateType
{
	Uninitialized,
	Initializing,
	Ready
};

static std::atomic<SymbolStateType> SymbolState { SymbolStateType::Uninitialized };
static bool SymbolsVerified = false;

// The symbol handler is prepared on a thread of its own, since reading the symbol file takes about half a second
// that the window need not wait for. A crash report waits for it, for at most SYMBOL_WAIT_MILLISECONDS.
static HANDLE SymbolThread = NULL;
static std::atomic<DWORD> SymbolThreadId { 0 };
static DWORD const SYMBOL_WAIT_MILLISECONDS = 5000;
static std::atomic<bool> SymbolWaitGaveUp { false };

// Entry gates. The first thread to fault owns the report and the exit; a second one parks
// rather than racing it, and an owner that faults again degrades instead of looping.
static std::atomic<DWORD> FirstCrashThreadId { 0 };
static std::atomic<DWORD> DumpingThreadId { 0 };
static std::atomic<DWORD> DumperThreadId { 0 };
static std::atomic<int> RecursionCount { 0 };

static HANDLE DumperThread = NULL;
static HANDLE DumperWakeEvent = NULL;
static HANDLE ArtifactsWrittenEvent = NULL;

// The crashing thread's machine state is copied here before it hands off, because a pointer
// into the faulting thread's own stack would not outlive the handoff.
static EXCEPTION_RECORD SavedRecord;
static CONTEXT SavedContext;
static EXCEPTION_POINTERS SavedPointers;
static DWORD CrashedThreadId = 0;
static SYSTEMTIME CrashTime;

static DWORD MainThreadId = 0;
static char ExecutableDirectory[MAX_PATH];
static char ExecutablePath[MAX_PATH];
static char ArtifactFolder[MAX_PATH];
static char RegisteredLogFile[MAX_PATH];
static char FullDumpPath[MAX_PATH];

// Report storage. Allocating any of this at crash time would depend on the heap that the
// crash may have been caused by.
static char ExceptionReport[EXCEPTION_REPORT_SIZE];
static bool ExceptionReportFinished = false;
static char PendingMessage[1024];

// A report being built. The crash report uses CrashReportSink; a thread that writes another report,
// such as the hang watchdog, selects its own sink so that the two never share text.
struct ReportSinkType
{
	char * Text;
	unsigned Capacity;
	unsigned Length;
};

static ReportSinkType CrashReportSink = { ExceptionReport, sizeof(ExceptionReport), 0 };
static thread_local ReportSinkType * ThreadReportSink = nullptr;

// Set while a report is built without calling the symbol handler, because the handler allocates.
static thread_local bool ThreadSymbolsOff = false;

struct ModuleEntryType
{
	DWORD_PTR Base;
	DWORD_PTR End;
	char Name[64];
	char Path[MAX_PATH];
};

static ModuleEntryType ModuleTable[MAX_MODULE_COUNT];
static unsigned ModuleCount = 0;

struct ExceptionCodeType
{
	DWORD Code;
	char const * Name;
	char const * Description;
};

// Raised by Wine, with the names of the library and the function as parameters.
static DWORD const EXCEPTION_WINE_STUB = 0x80000100;

static ExceptionCodeType const ExceptionCodes[] = {
	{ EXCEPTION_ACCESS_VIOLATION, "EXCEPTION_ACCESS_VIOLATION",
		"The thread tried to read from or write to a virtual address it does not have access to." },
	{ EXCEPTION_DATATYPE_MISALIGNMENT, "EXCEPTION_DATATYPE_MISALIGNMENT",
		"The thread tried to read or write misaligned data on hardware that does not fix it up." },
	{ EXCEPTION_BREAKPOINT, "EXCEPTION_BREAKPOINT",
		"A breakpoint was encountered." },
	{ EXCEPTION_SINGLE_STEP, "EXCEPTION_SINGLE_STEP",
		"A trace trap signaled that one instruction has executed." },
	{ EXCEPTION_ARRAY_BOUNDS_EXCEEDED, "EXCEPTION_ARRAY_BOUNDS_EXCEEDED",
		"The thread tried to access an array element that is out of bounds." },
	{ EXCEPTION_FLT_DENORMAL_OPERAND, "EXCEPTION_FLT_DENORMAL_OPERAND",
		"An operand in a floating point operation is denormal." },
	{ EXCEPTION_FLT_DIVIDE_BY_ZERO, "EXCEPTION_FLT_DIVIDE_BY_ZERO",
		"The thread tried to divide a floating point value by a floating point zero." },
	{ EXCEPTION_FLT_INEXACT_RESULT, "EXCEPTION_FLT_INEXACT_RESULT",
		"The result of a floating point operation cannot be represented exactly." },
	{ EXCEPTION_FLT_INVALID_OPERATION, "EXCEPTION_FLT_INVALID_OPERATION",
		"A floating point exception that is not otherwise represented." },
	{ EXCEPTION_FLT_OVERFLOW, "EXCEPTION_FLT_OVERFLOW",
		"The exponent of a floating point operation is greater than its type allows." },
	{ EXCEPTION_FLT_STACK_CHECK, "EXCEPTION_FLT_STACK_CHECK",
		"The floating point stack overflowed or underflowed." },
	{ EXCEPTION_FLT_UNDERFLOW, "EXCEPTION_FLT_UNDERFLOW",
		"The exponent of a floating point operation is less than its type allows." },
	{ EXCEPTION_INT_DIVIDE_BY_ZERO, "EXCEPTION_INT_DIVIDE_BY_ZERO",
		"The thread tried to divide an integer by zero." },
	{ EXCEPTION_INT_OVERFLOW, "EXCEPTION_INT_OVERFLOW",
		"An integer operation carried out of the most significant bit." },
	{ EXCEPTION_PRIV_INSTRUCTION, "EXCEPTION_PRIV_INSTRUCTION",
		"The thread tried to execute an instruction not allowed in the current machine mode." },
	{ EXCEPTION_IN_PAGE_ERROR, "EXCEPTION_IN_PAGE_ERROR",
		"A page that was not present could not be loaded, so the access failed." },
	{ EXCEPTION_ILLEGAL_INSTRUCTION, "EXCEPTION_ILLEGAL_INSTRUCTION",
		"The thread tried to execute an invalid instruction." },
	{ EXCEPTION_NONCONTINUABLE_EXCEPTION, "EXCEPTION_NONCONTINUABLE_EXCEPTION",
		"The thread tried to continue after an exception that cannot be continued from." },
	{ EXCEPTION_STACK_OVERFLOW, "EXCEPTION_STACK_OVERFLOW",
		"The thread used up its stack." },
	{ EXCEPTION_INVALID_DISPOSITION, "EXCEPTION_INVALID_DISPOSITION",
		"An exception handler returned an invalid disposition to the dispatcher." },
	{ EXCEPTION_GUARD_PAGE, "EXCEPTION_GUARD_PAGE",
		"The thread accessed memory allocated with the guard page modifier." },
	{ EXCEPTION_INVALID_HANDLE, "EXCEPTION_INVALID_HANDLE",
		"The thread used a handle that was invalid or of the wrong type." },
	{ CONTROL_C_EXIT, "CONTROL_C_EXIT",
		"The application was ended by a console control break." },
	{ MS_CPP_EXCEPTION, "EXCEPTION_CPP_UNHANDLED",
		"A C++ exception was thrown and nothing caught it." },
	{ 0xC0000409, "STATUS_STACK_BUFFER_OVERRUN",
		"A security check detected a buffer overrun or a comparable fatal condition." },
	{ 0xC0000374, "STATUS_HEAP_CORRUPTION",
		"The heap was found corrupt. The damage was usually done well before this point." },
	{ EXCEPTION_WINE_STUB, "EXCEPTION_WINE_STUB",
		"The game called a Windows function that this Wine does not have." },
	{ EXCEPTION_OPENTS_FATAL, "OPENTS_FATAL_ERROR",
		"The engine reported an unrecoverable error and ended the process itself." },
	{ EXCEPTION_OPENTS_TERMINATE, "OPENTS_TERMINATE",
		"The C++ runtime called terminate, usually for an uncaught exception or a failed allocation." },
	{ EXCEPTION_OPENTS_PURECALL, "OPENTS_PURE_VIRTUAL_CALL",
		"A pure virtual function was called, usually on a partly built or already destroyed object." },
	{ EXCEPTION_OPENTS_INVALID_PARAMETER, "OPENTS_INVALID_PARAMETER",
		"A C runtime function was called with an argument it rejects." },
	{ EXCEPTION_OPENTS_STALL, "OPENTS_MAIN_THREAD_STALL",
		"The main thread stopped pumping messages. The hang watchdog captured it while it was suspended." }
};

// Test faults are requested by name so that every path through this file can be reached
// without the game data the engine would otherwise need to reach them. The two paths that
// only exist while this subsystem is starting up are requested through the environment
// instead, because the launch options have not been read yet when they run.
static char TestMode[32];
static bool TestSectionFault = false;
static bool TestDumperFault = false;

static bool Resolve_Symbol(DWORD_PTR address, char * name, unsigned name_size, DWORD_PTR * displacement);
static bool Resolve_Line(DWORD_PTR address, char * file, unsigned file_size, unsigned * line);
static void Write_Crash_Artifacts(EXCEPTION_POINTERS * e_info, DWORD crashed_thread);
static void Show_Recursion_Notice(void);
[[noreturn]] static void Show_Exception_Dialog(void);


/// <summary>
/// Ends the process immediately, without unwinding.
/// </summary>
/// <remarks>
/// Returning through the normal exit path would run atexit handlers and static destructors
/// against the subsystems whose state the crash calls into question.
/// </remarks>
[[noreturn]] static void Terminate_Now(void)
{
	Debug_Log_Settle(LOG_SETTLE_WAIT_MILLISECONDS);
	TerminateProcess(GetCurrentProcess(), EXIT_FAILURE);
	__assume(0);
}


/// <summary>
/// Appends printf style text to the machine state report.
/// </summary>
/// <param name="format">The printf style format string to append.</param>
static void Exception_Printf(_Printf_format_string_ char const * format, ...)
{
	char scratch[EXCEPTION_SCRATCH_SIZE];
	va_list args;

	va_start(args, format);
	int const written = vsnprintf(scratch, sizeof(scratch), format, args);
	va_end(args);

	if (written <= 0) {
		return;
	}

	ReportSinkType & sink = (ThreadReportSink != nullptr) ? *ThreadReportSink : CrashReportSink;

	unsigned length = (unsigned)written;
	if (length > sizeof(scratch) - 1) {
		length = sizeof(scratch) - 1;
	}
	if (sink.Length + length > sink.Capacity - 1) {
		length = (unsigned)(sink.Capacity - 1 - sink.Length);
	}
	if (length == 0) {
		return;
	}

	memcpy(sink.Text + sink.Length, scratch, length);
	sink.Length += length;
	sink.Text[sink.Length] = '\0';
}


/// <summary>
/// Waits, for at most SYMBOL_WAIT_MILLISECONDS, while the symbol thread prepares the symbol handler, unless the
/// caller is that thread. After one wait has timed out, later calls return at once.
/// </summary>
static void Wait_For_Symbols(void)
{
	if (SymbolThread != NULL && SymbolState.load() == SymbolStateType::Initializing && GetCurrentThreadId() != SymbolThreadId.load()) {
		Wait_Once(SymbolWaitGaveUp, []() {return(WaitForSingleObject(SymbolThread, SYMBOL_WAIT_MILLISECONDS) == WAIT_OBJECT_0);});
	}
}


/// <summary>
/// Reports whether the symbol handler finished preparing and may be called.
/// </summary>
static bool Symbols_Usable(void)
{
	Wait_For_Symbols();
	return(SymbolState.load() == SymbolStateType::Ready && DbgHelpLockReady);
}


/// <summary>
/// Reports whether the dump writer may be called.
/// </summary>
/// <remarks>
/// Writing a dump needs the library loaded and the lock built, but not working symbols: a
/// machine with no symbol file still deserves the one artifact that carries the whole crash.
/// The exception is a fault raised while the symbol handler was still starting, where the
/// library's own state is what cannot be trusted.
/// </remarks>
static bool Dump_Allowed(void)
{
	Wait_For_Symbols();
	return(DbgHelpLockReady && SymbolState.load() != SymbolStateType::Initializing);
}


/// <summary>
/// Fills the module table from a snapshot of the modules currently loaded.
/// </summary>
/// <remarks>
/// Module bases make every raw address in the report meaningful even with no symbols at all,
/// and the full paths expose any injected library the loaded set would not otherwise show.
/// </remarks>
static void Capture_Module_Table(void)
{
	ModuleCount = 0;

	HANDLE const snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, GetCurrentProcessId());
	if (snapshot == INVALID_HANDLE_VALUE) {
		return;
	}

	MODULEENTRY32 entry;
	memset(&entry, 0, sizeof(entry));
	entry.dwSize = sizeof(entry);

	if (Module32First(snapshot, &entry)) {
		do {
			ModuleEntryType & slot = ModuleTable[ModuleCount];
			slot.Base = (DWORD_PTR)entry.modBaseAddr;
			slot.End = slot.Base + entry.modBaseSize;

			strncpy(slot.Name, entry.szModule, sizeof(slot.Name) - 1);
			slot.Name[sizeof(slot.Name) - 1] = '\0';
			strncpy(slot.Path, entry.szExePath, sizeof(slot.Path) - 1);
			slot.Path[sizeof(slot.Path) - 1] = '\0';

			ModuleCount++;
		} while (ModuleCount < MAX_MODULE_COUNT && Module32Next(snapshot, &entry));
	}

	CloseHandle(snapshot);
}


/// <summary>
/// Finds the loaded module that contains an address.
/// </summary>
/// <returns>The module table entry, or null when no loaded module covers the address.</returns>
static ModuleEntryType const * Module_For_Address(DWORD_PTR address)
{
	for (unsigned index = 0; index < ModuleCount; index++) {
		if (address >= ModuleTable[index].Base && address < ModuleTable[index].End) {
			return(&ModuleTable[index]);
		}
	}

	return(NULL);
}


/// <summary>
/// Appends everything but the address itself: the module, symbol, and source line it belongs to.
/// </summary>
/// <param name="address">The address to identify.</param>
static void Append_Address_Details(DWORD_PTR address, bool with_line = true)
{
	char symbol[256];
	char file[MAX_PATH];
	DWORD_PTR displacement = 0;
	unsigned line = 0;

	ModuleEntryType const * const module = Module_For_Address(address);
	if (module != NULL) {
		Exception_Printf("  %s+0x%IX", module->Name, address - module->Base);
	}

	if (Resolve_Symbol(address, symbol, sizeof(symbol), &displacement)) {
		Exception_Printf("  %s()+0x%IX", symbol, displacement);
	}

	if (with_line && Resolve_Line(address, file, sizeof(file), &line)) {
		Exception_Printf("  [%s:%u]", file, line);
	}
}


/// <summary>
/// Appends one code address with every identification the process can still supply for it.
/// </summary>
/// <param name="address">The address to describe.</param>
/// <param name="prefix">Text placed before the address, normally indentation.</param>
/// <param name="with_line">False to leave out the source line.</param>
static void Append_Address(DWORD_PTR address, char const * prefix, bool with_line = true)
{
	Exception_Printf("%s0x" ADDRESS_FORMAT, prefix, address);
	Append_Address_Details(address, with_line);
	Exception_Printf("\r\n");
}


// Every symbol handler entry point below is wrapped so that a fault inside it costs the report
// one line rather than the report. The guard has to sit inside the callee: the caller releases
// DbgHelpLock on the way out, and an exception crossing that boundary would strand it held.

static BOOL Guarded_Sym_From_Addr(DWORD_PTR address, DWORD64 * displacement, SYMBOL_INFO * symbol)
{
	__try {
		return(SymFromAddr(GetCurrentProcess(), (DWORD64)address, displacement, symbol));
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		return(FALSE);
	}
}


static BOOL Guarded_Sym_Get_Line(DWORD_PTR address, DWORD * displacement, IMAGEHLP_LINE64 * line)
{
	__try {
		return(SymGetLineFromAddr64(GetCurrentProcess(), (DWORD64)address, displacement, line));
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		return(FALSE);
	}
}


static BOOL Guarded_Stack_Walk(HANDLE thread, STACKFRAME64 * frame, CONTEXT * context,
			PREAD_PROCESS_MEMORY_ROUTINE64 reader = NULL)
{
	__try {
		return(StackWalk64(MACHINE_TYPE, GetCurrentProcess(), thread,
					frame, context, reader, SymFunctionTableAccess64, SymGetModuleBase64, NULL));
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		return(FALSE);
	}
}


// A writer that faults leaves no Win32 error behind, so its exception code goes to fault instead.
static BOOL Guarded_Mini_Dump_Write(HANDLE process, DWORD process_id, HANDLE file, MINIDUMP_TYPE flags,
			MINIDUMP_EXCEPTION_INFORMATION * info, DWORD * fault)
{
	__try {
		return(MiniDumpWriteDump(process, process_id, file, flags, info, NULL, NULL));
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		*fault = GetExceptionCode();
		return(FALSE);
	}
}


/// <summary>
/// Resolves an address to a symbol name and the offset into it.
/// </summary>
/// <returns>True when a symbol was found.</returns>
static bool Resolve_Symbol(DWORD_PTR address, char * name, unsigned name_size, DWORD_PTR * displacement)
{
	if (ThreadSymbolsOff || !Symbols_Usable()) {
		return(false);
	}

	char storage[sizeof(SYMBOL_INFO) + 256];
	memset(storage, 0, sizeof(storage));

	SYMBOL_INFO * const symbol = (SYMBOL_INFO *)storage;
	symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
	symbol->MaxNameLen = 255;

	DWORD64 offset = 0;

	EnterCriticalSection(&DbgHelpLock);
	BOOL const found = Guarded_Sym_From_Addr(address, &offset, symbol);
	LeaveCriticalSection(&DbgHelpLock);

	if (!found) {
		return(false);
	}

	strncpy(name, symbol->Name, name_size - 1);
	name[name_size - 1] = '\0';
	*displacement = (DWORD_PTR)offset;

	return(true);
}


/// <summary>
/// Resolves an address to the source file and line that generated it.
/// </summary>
/// <returns>True when line information was found.</returns>
static bool Resolve_Line(DWORD_PTR address, char * file, unsigned file_size, unsigned * line)
{
	if (ThreadSymbolsOff || !Symbols_Usable()) {
		return(false);
	}

	IMAGEHLP_LINE64 info;
	memset(&info, 0, sizeof(info));
	info.SizeOfStruct = sizeof(info);

	DWORD offset = 0;

	EnterCriticalSection(&DbgHelpLock);
	BOOL const found = Guarded_Sym_Get_Line(address, &offset, &info);
	LeaveCriticalSection(&DbgHelpLock);

	if (!found || info.FileName == NULL) {
		return(false);
	}

	strncpy(file, info.FileName, file_size - 1);
	file[file_size - 1] = '\0';
	*line = info.LineNumber;

	return(true);
}


/// <summary>
/// Describes a code address as "Name()+0x1a [file.cpp:34]", or as the name alone when the build
/// carries no line information. The file is named without its directory, so that the result fits
/// a report carrying one line per entry rather than a stack trace.
/// </summary>
/// <param name="address">The address to describe. For a return address, pass the byte before it,
/// or the description names the line after the call.</param>
/// <returns>True when the address was named; false empties the buffer.</returns>
bool Describe_Code_Address(void const * address, char * buffer, unsigned size)
{
	if (buffer == NULL || size == 0) {
		return(false);
	}

	buffer[0] = '\0';

	char symbol[256];
	DWORD_PTR displacement = 0;

	if (!Resolve_Symbol((DWORD_PTR)address, symbol, sizeof(symbol), &displacement)) {
		return(false);
	}

	char file[MAX_PATH];
	unsigned line = 0;

	if (Resolve_Line((DWORD_PTR)address, file, sizeof(file), &line)) {
		char const * name = file;
		for (char const * scan = file; *scan != '\0'; scan++) {
			if (*scan == '\\' || *scan == '/') {
				name = scan + 1;
			}
		}
		snprintf(buffer, size, "%s()+0x%IX [%s:%u]", symbol, displacement, name, line);
	} else {
		snprintf(buffer, size, "%s()+0x%IX", symbol, displacement);
	}

	buffer[size - 1] = '\0';

	return(true);
}


/// <summary>
/// Decodes one of the eight 80 bit x87 registers into an ordinary double.
/// </summary>
/// <remarks>
/// The 80 bit format stores the leading significand bit explicitly, unlike float and double,
/// so the whole mantissa is scaled by the unbiased exponent less the mantissa width.
/// </remarks>
static double Read_X87_Register(BYTE const * bytes)
{
	unsigned __int64 mantissa = 0;
	unsigned short sign_exponent = 0;

	memcpy(&mantissa, bytes, sizeof(mantissa));
	memcpy(&sign_exponent, bytes + 8, sizeof(sign_exponent));

	int const exponent = (int)(sign_exponent & 0x7FFF);
	double const sign = ((sign_exponent & 0x8000) != 0) ? -1.0 : 1.0;

	return(sign * ldexp((double)mantissa, exponent - 16383 - 63));
}


/// <summary>
/// Appends the name and meaning of the exception, and what it was doing to what address.
/// </summary>
static void Append_Exception_Description(EXCEPTION_RECORD const * record)
{
	char const * name = "UNKNOWN_EXCEPTION";
	char const * description = "The exception code is not one this handler recognizes.";

	for (unsigned index = 0; index < sizeof(ExceptionCodes) / sizeof(ExceptionCodes[0]); index++) {
		if (ExceptionCodes[index].Code == record->ExceptionCode) {
			name = ExceptionCodes[index].Name;
			description = ExceptionCodes[index].Description;
			break;
		}
	}

	Exception_Printf("Code        : 0x%08X %s\r\n", record->ExceptionCode, name);
	Exception_Printf("Description : %s\r\n", description);

	if ((record->ExceptionCode == EXCEPTION_ACCESS_VIOLATION || record->ExceptionCode == EXCEPTION_IN_PAGE_ERROR)
				&& record->NumberParameters >= 2) {

		char const * operation = "accessed";
		switch (record->ExceptionInformation[0]) {
			case 0:
				operation = "read from";
				break;

			case 1:
				operation = "written to";
				break;

			case 8:
				operation = "executed, which data execution prevention forbids";
				break;

			default:
				break;
		}

		Exception_Printf("Access      : 0x" ADDRESS_FORMAT " was %s.\r\n", (DWORD_PTR)record->ExceptionInformation[1], operation);
	}

	// A function that Wine knows by number only has no name to print.
	if (record->ExceptionCode == EXCEPTION_WINE_STUB && record->NumberParameters >= 2 && record->ExceptionInformation[1] > 0xFFFF) {
		Exception_Printf("Function    : %s in %s\r\n", (char const *)record->ExceptionInformation[1], (char const *)record->ExceptionInformation[0]);
	}

	// The engine's own codes carry their message as the first parameter, pointing into static
	// storage owned by whatever raised it.
	if (record->NumberParameters >= 1
				&& (record->ExceptionCode == EXCEPTION_OPENTS_FATAL
					|| record->ExceptionCode == EXCEPTION_OPENTS_PURECALL
					|| record->ExceptionCode == EXCEPTION_OPENTS_INVALID_PARAMETER
					|| record->ExceptionCode == EXCEPTION_OPENTS_TERMINATE)) {

		char const * const message = (char const *)record->ExceptionInformation[0];
		if (message != NULL && !IsBadStringPtrA(message, 1024)) {
			Exception_Printf("Message     : %s\r\n", message);
		}
	}

	// Bounded because a damaged record can point at itself, and the chain is only ever a few
	// records deep when it is intact.
	EXCEPTION_RECORD const * nested = record->ExceptionRecord;
	for (unsigned depth = 0; depth < 4 && nested != NULL; depth++) {
		if (IsBadReadPtr(nested, sizeof(EXCEPTION_RECORD))) {
			break;
		}

		Exception_Printf("Nested      : 0x%08X at 0x" ADDRESS_FORMAT "\r\n", nested->ExceptionCode, (DWORD_PTR)nested->ExceptionAddress);
		nested = nested->ExceptionRecord;
	}
}


#if defined(_M_X64)

/// <summary>
/// Appends the integer, segment and debug registers.
/// </summary>
static void Append_Registers(CONTEXT const * context)
{
	Exception_Printf("\r\nRegisters\r\n---------\r\n");
	Exception_Printf("Rip:%016I64X  Rsp:%016I64X  Rbp:%016I64X\r\n", context->Rip, context->Rsp, context->Rbp);
	Exception_Printf("Rax:%016I64X  Rbx:%016I64X  Rcx:%016I64X\r\n", context->Rax, context->Rbx, context->Rcx);
	Exception_Printf("Rdx:%016I64X  Rsi:%016I64X  Rdi:%016I64X\r\n", context->Rdx, context->Rsi, context->Rdi);
	Exception_Printf("R8 :%016I64X  R9 :%016I64X  R10:%016I64X\r\n", context->R8, context->R9, context->R10);
	Exception_Printf("R11:%016I64X  R12:%016I64X  R13:%016I64X\r\n", context->R11, context->R12, context->R13);
	Exception_Printf("R14:%016I64X  R15:%016I64X\r\n", context->R14, context->R15);
	Exception_Printf("EFlags:%08X\r\n", context->EFlags);
	Exception_Printf("CS:%04X  SS:%04X  DS:%04X  ES:%04X  FS:%04X  GS:%04X\r\n",
				context->SegCs, context->SegSs, context->SegDs, context->SegEs, context->SegFs, context->SegGs);

	if ((context->ContextFlags & CONTEXT_DEBUG_REGISTERS) == CONTEXT_DEBUG_REGISTERS) {
		Exception_Printf("Dr0:%016I64X  Dr1:%016I64X  Dr2:%016I64X  Dr3:%016I64X\r\n",
					context->Dr0, context->Dr1, context->Dr2, context->Dr3);
		Exception_Printf("Dr6:%016I64X  Dr7:%016I64X\r\n", context->Dr6, context->Dr7);
	}
}

#endif


static void Append_X87_Register(unsigned index, BYTE const * bytes)
{
	Exception_Printf("ST%u : ", index);
	for (int position = 9; position >= 0; position--) {
		Exception_Printf("%02X", bytes[position]);
	}
	Exception_Printf("   %+.17e\r\n", Read_X87_Register(bytes));
}


static void Append_Xmm_Register(unsigned index, BYTE const * bytes)
{
	unsigned word[4];
	memcpy(word, bytes, sizeof(word));
	Exception_Printf("XMM%u: %08X %08X %08X %08X\r\n", index, word[3], word[2], word[1], word[0]);
}


#if defined(_M_X64)

/// <summary>
/// Appends the x87 control state, the eight x87 registers, and the SSE state.
/// </summary>
static void Append_Floating_Point(CONTEXT const * context)
{
	if ((context->ContextFlags & CONTEXT_FLOATING_POINT) != CONTEXT_FLOATING_POINT) {
		return;
	}

	XMM_SAVE_AREA32 const & save = context->FltSave;

	Exception_Printf("\r\nFloating point\r\n--------------\r\n");
	// The tag is the abridged FXSAVE form, one valid bit per register rather than two.
	Exception_Printf("Control:%04X  Status:%04X  Tag:%02X\r\n", save.ControlWord, save.StatusWord, save.TagWord);
	Exception_Printf("ErrorOffset:%08X  ErrorSelector:%04X\r\n", save.ErrorOffset, save.ErrorSelector);
	Exception_Printf("DataOffset:%08X  DataSelector:%04X\r\n", save.DataOffset, save.DataSelector);

	for (unsigned index = 0; index < 8; index++) {
		Append_X87_Register(index, (BYTE const *)&save.FloatRegisters[index]);
	}

	Exception_Printf("MXCSR:%08X\r\n", context->MxCsr);

	for (unsigned index = 0; index < 16; index++) {
		Append_Xmm_Register(index, (BYTE const *)&save.XmmRegisters[index]);
	}
}

#endif


/// <summary>
/// Appends the instruction bytes at the faulting address.
/// </summary>
static void Append_Code_Bytes(CONTEXT const * context)
{
	BYTE const * const code = (BYTE const *)Instruction_Pointer(context);

	Exception_Printf("Bytes       : ");
	for (unsigned index = 0; index < NUM_CODE_BYTES; index++) {
		if (IsBadReadPtr(code + index, 1)) {
			Exception_Printf("?? ");
		} else {
			Exception_Printf("%02X ", code[index]);
		}
	}
	Exception_Printf("\r\n");
}


#if defined(_M_X64)

/// <summary>
/// Appends the return addresses reachable by unwinding through the loaded images' unwind tables.
/// </summary>
/// <remarks>
/// This needs no symbol handler, so it still produces a usable list of return addresses when
/// the symbol driven walk below fails outright.
/// </remarks>
static void Append_Frame_Chain(CONTEXT const * context)
{
	Exception_Printf("\r\nCall stack (unwind tables)\r\n--------------------------\r\n");

	// The walk yields return addresses, so the faulting instruction is not in it and is
	// listed here for the two walks to start from the same place.
	Append_Address(Instruction_Pointer(context), "  ");

	CONTEXT working = *context;
	DWORD64 previous = 0;

	for (unsigned depth = 0; depth < MAX_FRAME_DEPTH; depth++) {
		DWORD64 image_base = 0;
		RUNTIME_FUNCTION * const entry = RtlLookupFunctionEntry(working.Rip, &image_base, NULL);

		if (entry == NULL) {
			// Only the faulting frame can be a leaf with no table entry; every caller reached
			// by unwinding contains a call, so a miss there ends the stack.
			if (depth != 0 || IsBadReadPtr((void const *)working.Rsp, sizeof(DWORD64))) {
				break;
			}
			working.Rip = *(DWORD64 const *)working.Rsp;
			working.Rsp += sizeof(DWORD64);
		} else {
			PVOID handler_data = NULL;
			DWORD64 establisher = 0;
			RtlVirtualUnwind(UNW_FLAG_NHANDLER, image_base, working.Rip, entry, &working,
						&handler_data, &establisher, NULL);
		}

		// The stack grows down, so a frame that does not move to a higher address is a
		// corrupt or looping chain rather than a caller.
		if (working.Rip == 0 || working.Rsp <= previous) {
			break;
		}

		Append_Address((DWORD_PTR)working.Rip, "  ");
		previous = working.Rsp;
	}
}

#endif


/// <summary>
/// Appends the call stack as reconstructed by the symbol handler.
/// </summary>
/// <param name="context">The machine state to start the walk from.</param>
/// <param name="thread">The thread the state was taken from: the current thread for a crash, or a
/// suspended thread for a stall.</param>
static void Append_Call_Stack(CONTEXT const * context, HANDLE thread)
{
	Exception_Printf("\r\nCall stack (symbol handler)\r\n---------------------------\r\n");

	if (!Symbols_Usable()) {
		Exception_Printf("  <no symbol handler; skipped>\r\n");
		return;
	}

	// The walk updates the context it is given, so it gets a copy. The original is the
	// evidence, and the rest of the report still needs it intact.
	CONTEXT working = *context;

	STACKFRAME64 frame;
	memset(&frame, 0, sizeof(frame));
	frame.AddrPC.Offset = Instruction_Pointer(&working);
	frame.AddrPC.Mode = AddrModeFlat;
	frame.AddrFrame.Offset = Frame_Pointer(&working);
	frame.AddrFrame.Mode = AddrModeFlat;
	frame.AddrStack.Offset = Stack_Pointer(&working);
	frame.AddrStack.Mode = AddrModeFlat;

	for (unsigned depth = 0; depth < MAX_FRAME_DEPTH; depth++) {
		EnterCriticalSection(&DbgHelpLock);
		BOOL const walked = Guarded_Stack_Walk(thread, &frame, &working);
		LeaveCriticalSection(&DbgHelpLock);

		if (!walked || frame.AddrPC.Offset == 0) {
			break;
		}

		Append_Address((DWORD_PTR)frame.AddrPC.Offset, "  ");
	}
}


/// <summary>
/// Appends the loaded modules with the address range each one occupies.
/// </summary>
static void Append_Module_List(void)
{
	Exception_Printf("\r\nLoaded modules\r\n--------------\r\n");

	for (unsigned index = 0; index < ModuleCount; index++) {
		ModuleEntryType const & module = ModuleTable[index];
		Exception_Printf("0x" ADDRESS_FORMAT " - 0x" ADDRESS_FORMAT "  %s\r\n", module.Base, module.End, module.Path);
	}
}


/// <summary>
/// Appends the system memory position at the time of the crash.
/// </summary>
static void Append_Memory_Status(void)
{
	MEMORYSTATUSEX status;
	memset(&status, 0, sizeof(status));
	status.dwLength = sizeof(status);

	if (!GlobalMemoryStatusEx(&status)) {
		return;
	}

	Exception_Printf("\r\nMemory\r\n------\r\n");
	Exception_Printf("Load          : %u%%\r\n", status.dwMemoryLoad);
	Exception_Printf("Physical      : %I64u MB free of %I64u MB\r\n",
				status.ullAvailPhys / (1024 * 1024), status.ullTotalPhys / (1024 * 1024));
	Exception_Printf("Page file     : %I64u MB free of %I64u MB\r\n",
				status.ullAvailPageFile / (1024 * 1024), status.ullTotalPageFile / (1024 * 1024));
	Exception_Printf("Address space : %I64u MB free of %I64u MB\r\n",
				status.ullAvailVirtual / (1024 * 1024), status.ullTotalVirtual / (1024 * 1024));
}


/// <summary>
/// Appends a raw scan of the stack, identifying the values that could be code addresses.
/// </summary>
static void Append_Stack_Dump(CONTEXT const * context)
{
	Exception_Printf("\r\nStack dump (* marks a possible code address)\r\n");
	Exception_Printf("-------------------------------------------\r\n");

	DWORD_PTR const * const stack = (DWORD_PTR const *)Stack_Pointer(context);

	for (unsigned index = 0; index < MAX_STACK_DUMP; index++) {
		DWORD_PTR const * const slot = stack + index;

		if (IsBadReadPtr(slot, sizeof(DWORD_PTR))) {
			Exception_Printf("0x" ADDRESS_FORMAT ": " ADDRESS_UNREADABLE "\r\n", (DWORD_PTR)slot);
			continue;
		}

		DWORD_PTR const value = *slot;
		Exception_Printf("0x" ADDRESS_FORMAT ": 0x" ADDRESS_FORMAT, (DWORD_PTR)slot, value);

		if (Module_For_Address(value) != NULL) {
			Exception_Printf(" *");
			Append_Address_Details(value);
		}

		Exception_Printf("\r\n");
	}
}


// Each risky section of the report runs behind its own guard, so that one section faulting
// costs a marker rather than everything the report had still to say. The guards only bite
// when the report runs on the dumper thread; inside a filter a nested fault is not catchable,
// which is what the latch in the filter exists to end.

static void Guarded_Exception_Description(EXCEPTION_RECORD const * record)
{
	__try {
		Append_Exception_Description(record);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		Exception_Printf("  <exception description faulted>\r\n");
	}
}


static void Guarded_Crash_Site(CONTEXT const * context)
{
	__try {
		Exception_Printf("\r\nCrash site\r\n----------\r\n");
		Append_Address(Instruction_Pointer(context), "Address     : ");
		Append_Code_Bytes(context);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		Exception_Printf("  <crash site faulted>\r\n");
	}
}


/// <summary>
/// Appends how busy the stalled thread was and how the machine's memory stood.
/// </summary>
static void Append_Stall_Load(ULONGLONG busy_milliseconds, ULONGLONG stalled_milliseconds)
{
	if (busy_milliseconds != ULLONG_MAX) {
		Exception_Printf("CPU         : %I64u ms used of the %I64u ms stall\r\n", busy_milliseconds, stalled_milliseconds);
	}

	MEMORYSTATUSEX status;
	memset(&status, 0, sizeof(status));
	status.dwLength = sizeof(status);

	if (GlobalMemoryStatusEx(&status)) {
		Exception_Printf("Memory      : %u%% in use, %I64u MB physical free of %I64u MB, %I64u MB address space free\r\n",
					status.dwMemoryLoad, status.ullAvailPhys / (1024 * 1024), status.ullTotalPhys / (1024 * 1024),
					status.ullAvailVirtual / (1024 * 1024));
	}

	PROCESS_MEMORY_COUNTERS_EX counters;
	memset(&counters, 0, sizeof(counters));
	counters.cb = sizeof(counters);

	if (GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS *)&counters, sizeof(counters))) {
		Exception_Printf("Process     : %I64u MB working set, %I64u MB private, %lu page faults\r\n",
					(ULONGLONG)counters.WorkingSetSize / (1024 * 1024), (ULONGLONG)counters.PrivateUsage / (1024 * 1024),
					counters.PageFaultCount);
	}
}


static void Guarded_Registers(CONTEXT const * context)
{
	__try {
		Append_Registers(context);
		Append_Floating_Point(context);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		Exception_Printf("  <register dump faulted>\r\n");
	}
}


static void Guarded_Frame_Chain(CONTEXT const * context)
{
	__try {
		if (TestSectionFault) {
			*(volatile int *)16 = 1;
		}
		Append_Frame_Chain(context);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		Exception_Printf("  <frame chain walk faulted>\r\n");
	}
}


static void Guarded_Call_Stack(CONTEXT const * context, HANDLE thread)
{
	__try {
		Append_Call_Stack(context, thread);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		Exception_Printf("  <call stack walk faulted (corrupt stack or symbols); skipped>\r\n");
	}
}


static void Guarded_Module_List(void)
{
	__try {
		Append_Module_List();
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		Exception_Printf("  <module list faulted>\r\n");
	}
}


static void Guarded_Memory_Status(void)
{
	__try {
		Append_Memory_Status();
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		Exception_Printf("  <memory status faulted>\r\n");
	}
}


static void Guarded_Stack_Dump(CONTEXT const * context)
{
	__try {
		Append_Stack_Dump(context);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		Exception_Printf("  <stack dump faulted; truncated>\r\n");
	}
}


static void Guarded_Capture_Module_Table(void)
{
	__try {
		Capture_Module_Table();
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		ModuleCount = 0;
	}
}


/// <summary>
/// Reads the linker timestamp out of the running image's headers.
/// </summary>
/// <returns>True when the headers were readable.</returns>
static bool Get_Link_Time(SYSTEMTIME * when)
{
	BYTE const * const base = (BYTE const *)GetModuleHandle(NULL);
	if (base == NULL || IsBadReadPtr(base, sizeof(IMAGE_DOS_HEADER))) {
		return(false);
	}

	IMAGE_DOS_HEADER const * const dos = (IMAGE_DOS_HEADER const *)base;
	if (dos->e_magic != IMAGE_DOS_SIGNATURE) {
		return(false);
	}

	IMAGE_NT_HEADERS const * const headers = (IMAGE_NT_HEADERS const *)(base + dos->e_lfanew);
	if (IsBadReadPtr(headers, sizeof(IMAGE_NT_HEADERS)) || headers->Signature != IMAGE_NT_SIGNATURE) {
		return(false);
	}

	// The header counts seconds from the start of 1970, which is 11644473600 seconds after
	// the epoch file times are measured from.
	unsigned __int64 const stamp = (11644473600ULL + headers->FileHeader.TimeDateStamp) * 10000000ULL;

	FILETIME file_time;
	file_time.dwLowDateTime = (DWORD)(stamp & 0xFFFFFFFF);
	file_time.dwHighDateTime = (DWORD)(stamp >> 32);

	return(FileTimeToSystemTime(&file_time, when) != FALSE);
}


/// <summary>
/// Appends the image's pdb identity, which names the symbol file that matches this executable.
/// </summary>
static void Append_Symbol_File_Id(void)
{
	char id[STALL_BUILD_ID_SIZE];
	if (Pe_Debug_Id(GetModuleHandle(NULL), id, sizeof(id))) {
		Exception_Printf("PDB id      : %s\r\n", id);
	}
}


// Names Wine or Proton in the report, and writes nothing on Windows.
static void Append_Wine_Host(void)
{
	if (Running_On_Wine()) {
		Exception_Printf("System      : %s\r\n", Wine_Description());
	}
}


/// <summary>
/// Builds the whole machine state report into the static report buffer.
/// </summary>
/// <param name="e_info">The saved machine state of the crashing thread.</param>
/// <param name="crashed_thread">The thread that faulted.</param>
static void Build_Exception_Report(EXCEPTION_POINTERS * e_info, DWORD crashed_thread)
{
	CrashReportSink.Length = 0;
	ExceptionReport[0] = '\0';

	Exception_Printf("OpenYR exception report\r\n");
	Exception_Printf("=======================\r\n\r\n");

	Exception_Printf("Time        : %04u-%02u-%02u %02u:%02u:%02u\r\n",
				CrashTime.wYear, CrashTime.wMonth, CrashTime.wDay,
				CrashTime.wHour, CrashTime.wMinute, CrashTime.wSecond);
	Exception_Printf("Version     : %s\r\n", Version_Name());

	SYSTEMTIME link_time;
	if (Get_Link_Time(&link_time)) {
		Exception_Printf("Linked      : %04u-%02u-%02u %02u:%02u:%02u UTC\r\n",
					link_time.wYear, link_time.wMonth, link_time.wDay,
					link_time.wHour, link_time.wMinute, link_time.wSecond);
	}

#ifdef _DEBUG
	Exception_Printf("Build       : Debug\r\n");
#else
	Exception_Printf("Build       : Release\r\n");
#endif

	Append_Symbol_File_Id();
	Append_Wine_Host();

	Exception_Printf("Executable  : %s\r\n", ExecutablePath);
	Exception_Printf("Command line: %s\r\n", GetCommandLineA());
	Exception_Printf("Thread      : 0x%04X%s\r\n", crashed_thread,
				(crashed_thread == MainThreadId) ? " (main thread)" : "");

	if (!Symbols_Usable()) {
		Exception_Printf("Symbols     : unavailable, so addresses are reported without names\r\n");
	} else if (!SymbolsVerified) {
		Exception_Printf("Symbols     : no matching symbol file was found for the executable\r\n");
	}

	Exception_Printf("\r\nException\r\n---------\r\n");

	if (e_info == NULL || e_info->ExceptionRecord == NULL || e_info->ContextRecord == NULL) {
		Exception_Printf("No machine context was available, so the report ends here.\r\n");
		ExceptionReportFinished = true;
		return;
	}

	Guarded_Exception_Description(e_info->ExceptionRecord);
	Guarded_Crash_Site(e_info->ContextRecord);
	Guarded_Registers(e_info->ContextRecord);
	Guarded_Frame_Chain(e_info->ContextRecord);
	Guarded_Call_Stack(e_info->ContextRecord, GetCurrentThread());
	Guarded_Module_List();
	Guarded_Memory_Status();
	Guarded_Stack_Dump(e_info->ContextRecord);

	ExceptionReportFinished = true;
}


/// <summary>
/// Writes a buffer, then an optional second one, to a new file, replacing any file already at that path.
/// </summary>
/// <param name="second">A buffer written after the first, or null for none. It is written even when the first write fails.</param>
/// <returns>True when every buffer reached the file.</returns>
static bool Write_Whole_File(char const * path, void const * data, DWORD length, DWORD flags,
			void const * second = NULL, DWORD second_length = 0)
{
	HANDLE const file = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, flags, NULL);
	if (file == INVALID_HANDLE_VALUE) {
		return(false);
	}

	DWORD written = 0;
	BOOL ok = WriteFile(file, data, length, &written, NULL);
	bool complete = ok != FALSE && written == length;
	if (second != NULL) {
		written = 0;
		ok = WriteFile(file, second, second_length, &written, NULL);
		complete = complete && ok != FALSE && written == second_length;
	}
	CloseHandle(file);

	return(complete);
}


// The longest the game waits for the dump writer. A writer that is still at work is left alone, since ending it could leave threads suspended.
constexpr DWORD DUMP_WRITER_WAIT_MILLISECONDS = 60000;


static MINIDUMP_TYPE Dump_Flags(bool full_memory)
{
	// A full memory dump already contains everything the indirect scan would collect, so
	// asking for both only buys a pointer chase across every thread stack.
	return(full_memory ? (MINIDUMP_TYPE)(MiniDumpNormal | MiniDumpWithDataSegs | MiniDumpWithFullMemory)
				: (MINIDUMP_TYPE)(MiniDumpNormal | MiniDumpWithDataSegs | MiniDumpWithIndirectlyReferencedMemory));
}


/// <summary>
/// Writes a minidump of a process, this one or the game that started this one to have it written.
/// </summary>
/// <param name="info">The thread that crashed and its exception, or null for a dump with no exception record.</param>
/// <returns>Zero when the dump was written, otherwise the Win32 error, or the fault code when the writer faulted.</returns>
static DWORD Write_Dump_Of(HANDLE process, DWORD process_id, char const * path, bool full_memory, MINIDUMP_EXCEPTION_INFORMATION * info)
{
	// Deliberately cached rather than written through: the dump is written as a long series
	// of small writes, and forcing each one to the disk turns a full memory dump from seconds
	// into minutes of apparent hang.
	HANDLE const file = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS,
				FILE_ATTRIBUTE_NORMAL | FILE_FLAG_RANDOM_ACCESS, NULL);
	if (file == INVALID_HANDLE_VALUE) {
		return(GetLastError());
	}

	SetLastError(ERROR_SUCCESS);
	DWORD fault = 0;
	BOOL const written = Guarded_Mini_Dump_Write(process, process_id, file, Dump_Flags(full_memory), info, &fault);
	DWORD const writer_error = GetLastError();
	CloseHandle(file);

	if (written != FALSE) {
		return(0);
	}
	return((fault != 0) ? fault : (writer_error != 0) ? writer_error : ERROR_GEN_FAILURE);
}


/// <summary>
/// Has a second copy of this program write a minidump of this process.
/// </summary>
/// <remarks>
/// The writer suspends every thread of the process it reads until the dump is complete, and it allocates and loads modules
/// while it does so. Written from inside, a dump waits for ever when one of the suspended threads holds the lock of the heap
/// or of the loader, and the game with it. A writer in another process needs none of the game's locks.
/// </remarks>
/// <returns>Zero when the dump was written, otherwise the reason.</returns>
static DWORD Write_Dump_From_Outside(char const * path, bool full_memory, DWORD thread_id, EXCEPTION_POINTERS * pointers)
{
	char command[MAX_PATH * 2 + 128];
	int const length = snprintf(command, sizeof(command), "\"%s\"%s%lu,%lu,%p,%d,%s", ExecutablePath, EXCEPTION_DUMP_WRITER_SWITCH,
				GetCurrentProcessId(), thread_id, (void *)pointers, full_memory ? 1 : 0, path);
	if (length <= 0 || length >= (int)sizeof(command)) {
		return(ERROR_BUFFER_OVERFLOW);
	}

	STARTUPINFOA startup;
	memset(&startup, 0, sizeof(startup));
	startup.cb = sizeof(startup);
	PROCESS_INFORMATION writer;
	memset(&writer, 0, sizeof(writer));
	if (!CreateProcessA(ExecutablePath, command, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &startup, &writer)) {
		return(GetLastError());
	}

	DWORD result = WAIT_TIMEOUT;
	if (WaitForSingleObject(writer.hProcess, full_memory ? INFINITE : DUMP_WRITER_WAIT_MILLISECONDS) == WAIT_OBJECT_0) {
		GetExitCodeProcess(writer.hProcess, &result);
	}
	CloseHandle(writer.hThread);
	CloseHandle(writer.hProcess);
	return(result);
}


/// <summary>
/// Reads a yes or no launch option of Phobos straight from the command line, which is not parsed yet when the handler is installed.
/// The option alone, or with any value but no, false and 0, means yes.
/// </summary>
static bool Launch_Flag(char const * option, bool fallback)
{
	size_t const length = strlen(option);
	for (char const * place = GetCommandLineA(); *place != '\0'; place++) {
		if (_strnicmp(place, option, length) != 0 || (place != GetCommandLineA() && place[-1] != ' ' && place[-1] != '"')) {
			continue;
		}
		char const * const value = place + length;
		if (*value == '=') {
			return(_strnicmp(value + 1, "no", 2) != 0 && _strnicmp(value + 1, "false", 5) != 0 && value[1] != '0');
		}
		if (*value == '\0' || *value == ' ' || *value == '"') {
			return(true);
		}
	}
	return(fallback);
}


void Exception_Run_Dump_Writer(void)
{
	char const * const request = strstr(GetCommandLineA(), EXCEPTION_DUMP_WRITER_SWITCH);
	if (request == NULL) {
		return;
	}

	unsigned long process_id = 0;
	unsigned long thread_id = 0;
	void * pointers = NULL;
	int full_memory = 0;
	int path_start = 0;
	if (sscanf(request + strlen(EXCEPTION_DUMP_WRITER_SWITCH), "%lu,%lu,%p,%d,%n", &process_id, &thread_id, &pointers, &full_memory, &path_start) != 4
				|| path_start == 0) {
		TerminateProcess(GetCurrentProcess(), ERROR_INVALID_PARAMETER);
	}

	HANDLE const process = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ | PROCESS_DUP_HANDLE, FALSE, process_id);
	if (process == NULL) {
		TerminateProcess(GetCurrentProcess(), GetLastError());
	}

	MINIDUMP_EXCEPTION_INFORMATION info;
	memset(&info, 0, sizeof(info));
	info.ThreadId = thread_id;
	info.ExceptionPointers = (EXCEPTION_POINTERS *)pointers;
	info.ClientPointers = TRUE;

	// Ended at once: nothing of the game has started, so nothing of it is shut down.
	TerminateProcess(GetCurrentProcess(), Write_Dump_Of(process, process_id, request + strlen(EXCEPTION_DUMP_WRITER_SWITCH) + path_start,
				full_memory != 0, (pointers != NULL) ? &info : NULL));
}


/// <summary>
/// Writes a minidump of this process.
/// </summary>
/// <param name="path">The file to write.</param>
/// <param name="full_memory">True to include the whole address space rather than a summary.</param>
/// <param name="thread_id">The thread the dump names as the one that stopped. Used only with pointers.</param>
/// <param name="pointers">The exception record and machine state for that thread, or null for a dump
/// with no exception record.</param>
/// <param name="error">Receives the reason a dump was not written: the Win32 error, or the fault code when the
/// writer faulted. Zero when the dump was not allowed yet. Null to ignore the reason.</param>
/// <returns>True when the dump was written.</returns>
static bool Write_Mini_Dump(char const * path, bool full_memory, DWORD thread_id, EXCEPTION_POINTERS * pointers, DWORD * error)
{
	if (error != NULL) {
		*error = 0;
	}
	if (!Dump_Allowed()) {
		return(false);
	}

	DWORD result = Write_Dump_From_Outside(path, full_memory, thread_id, pointers);

	// After a crash there is no game left to stop, so the dump is then tried from inside. A stall may still pass.
	if (result != 0 && pointers != NULL) {
		MINIDUMP_EXCEPTION_INFORMATION info;
		memset(&info, 0, sizeof(info));

		// The dump normally runs on the dumper thread, so the thread to open the dump on has to
		// be named explicitly. Left to itself the dump would present the reporting thread.
		info.ThreadId = thread_id;
		info.ExceptionPointers = pointers;
		info.ClientPointers = FALSE;

		EnterCriticalSection(&DbgHelpLock);
		result = Write_Dump_Of(GetCurrentProcess(), GetCurrentProcessId(), path, full_memory, &info);
		LeaveCriticalSection(&DbgHelpLock);
	}

	if (error != NULL) {
		*error = result;
	}
	return(result == 0);
}


/// <summary>
/// Copies the tail of the current debug log into the artifact folder.
/// </summary>
/// <returns>True when a copy was made.</returns>
/// <remarks>
/// The path was registered during startup and is read here as plain text. Asking the logger
/// for it now would enter a lock that the crashing thread may already hold.
/// </remarks>
static bool Copy_Log_Tail(void)
{
	if (RegisteredLogFile[0] == '\0') {
		return(false);
	}
	Debug_Log_Settle(LOG_SETTLE_WAIT_MILLISECONDS);

	HANDLE const source = CreateFileA(RegisteredLogFile, GENERIC_READ,
				FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
	if (source == INVALID_HANDLE_VALUE) {
		return(false);
	}

	LARGE_INTEGER size;
	if (!GetFileSizeEx(source, &size)) {
		CloseHandle(source);
		return(false);
	}

	LARGE_INTEGER position;
	position.QuadPart = (size.QuadPart > LOG_TAIL_BYTES) ? (size.QuadPart - LOG_TAIL_BYTES) : 0;

	if (!SetFilePointerEx(source, position, NULL, FILE_BEGIN)) {
		CloseHandle(source);
		return(false);
	}

	char path[MAX_PATH];
	snprintf(path, sizeof(path), "%s\\debug-tail.log", ArtifactFolder);

	HANDLE const target = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS,
				FILE_ATTRIBUTE_NORMAL, NULL);
	if (target == INVALID_HANDLE_VALUE) {
		CloseHandle(source);
		return(false);
	}

	static char transfer[32768];
	bool ok = true;

	for (;;) {
		DWORD read = 0;
		if (!ReadFile(source, transfer, sizeof(transfer), &read, NULL)) {
			ok = false;
			break;
		}
		if (read == 0) {
			break;
		}

		DWORD written = 0;
		if (!WriteFile(target, transfer, read, &written, NULL) || written != read) {
			ok = false;
			break;
		}
	}

	CloseHandle(target);
	CloseHandle(source);

	return(ok);
}


static void Exceptions_Root(char * root, size_t root_size)
{
	snprintf(root, root_size, "%s\\Exceptions", ExecutableDirectory);
}


static void Exception_Folder_Path(char * folder, size_t folder_size, char const * root, char const * prefix, SYSTEMTIME const & when)
{
	snprintf(folder, folder_size, "%s\\%s%04u%02u%02u-%02u%02u%02u-%u", root, prefix,
				when.wYear, when.wMonth, when.wDay, when.wHour, when.wMinute, when.wSecond,
				GetCurrentProcessId());
}


/// <summary>
/// Keeps a copy of this build's pdb for the reports of an autotest run.
/// </summary>
/// <param name="kept">Receives the copy's folder, relative to the executable's, or an empty string.</param>
/// <returns>True when a copy of this build's pdb is in Exceptions\symbols.</returns>
/// <remarks>
/// The folder is named as a symbol store names it, by the pdb's file name and the image's GUID and age, so a
/// copy is made once per build. A test harness replaces the pdb next to the executable when it starts
/// another build, after which a dump from this one could no longer be read. Players' runs keep nothing: the
/// pdb is over 100 MB and they have no use for it.
/// </remarks>
static bool Keep_Symbol_File(char * kept, unsigned kept_size)
{
	kept[0] = '\0';
	if (!AutoTest_Active()) {
		return(false);
	}

	char key[STALL_BUILD_ID_SIZE];
	if (!Pe_Debug_Key(GetModuleHandle(NULL), key, sizeof(key))) {
		return(false);
	}

	char source[MAX_PATH];
	strncpy(source, ExecutablePath, sizeof(source) - 1);
	source[sizeof(source) - 1] = '\0';
	char * const dot = strrchr(source, '.');
	if (dot == NULL || dot + 4 >= source + sizeof(source)) {
		return(false);
	}
	strcpy(dot, ".pdb");

	char const * name = strrchr(source, '\\');
	name = (name != NULL) ? name + 1 : source;

	char folder[MAX_PATH];
	char root[MAX_PATH];
	Exceptions_Root(root, sizeof(root));
	CreateDirectoryA(root, NULL);
	snprintf(folder, sizeof(folder), "%s\\symbols", root);
	CreateDirectoryA(folder, NULL);
	snprintf(folder, sizeof(folder), "%s\\symbols\\%s", root, name);
	CreateDirectoryA(folder, NULL);
	snprintf(folder, sizeof(folder), "%s\\symbols\\%s\\%s", root, name, key);
	CreateDirectoryA(folder, NULL);

	char target[MAX_PATH];
	snprintf(target, sizeof(target), "%s\\%s", folder, name);

	if (GetFileAttributesA(target) == INVALID_FILE_ATTRIBUTES) {
		char partial[MAX_PATH];
		snprintf(partial, sizeof(partial), "%s.part", target);
		if (!CopyFileA(source, partial, FALSE) || !MoveFileExA(partial, target, MOVEFILE_REPLACE_EXISTING)) {
			DeleteFileA(partial);
			return(false);
		}
	}

	snprintf(kept, kept_size, "Exceptions\\symbols\\%s\\%s", name, key);
	return(true);
}


/// <summary>
/// Creates the folder that holds every artifact for this crash.
/// </summary>
/// <returns>True when a folder of its own was created.</returns>
static bool Create_Artifact_Folder(void)
{
	char root[MAX_PATH];
	Exceptions_Root(root, sizeof(root));
	CreateDirectoryA(root, NULL);

	Exception_Folder_Path(ArtifactFolder, sizeof(ArtifactFolder), root, "exception-", CrashTime);

	if (!CreateDirectoryA(ArtifactFolder, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) {
		// Somewhere to write beats nowhere. Beside the executable is where the player will
		// look anyway.
		strncpy(ArtifactFolder, ExecutableDirectory, sizeof(ArtifactFolder) - 1);
		ArtifactFolder[sizeof(ArtifactFolder) - 1] = '\0';
		return(false);
	}

	return(true);
}


/// <summary>
/// Writes every artifact for this crash into a folder of its own.
/// </summary>
/// <param name="e_info">The saved machine state of the crashing thread.</param>
/// <param name="crashed_thread">The thread that faulted, which is not this one on the dumper.</param>
static void Write_Crash_Artifacts(EXCEPTION_POINTERS * e_info, DWORD crashed_thread)
{
	Create_Artifact_Folder();
	Guarded_Capture_Module_Table();

	// The minidump goes first. Everything after it can fault on damaged state, and this is
	// the artifact that keeps its value when the rest of the report does not survive.
	char dump_path[MAX_PATH];
	snprintf(dump_path, sizeof(dump_path), "%s\\minidump.dmp", ArtifactFolder);
	bool const dumped = Write_Mini_Dump(dump_path, Launch_Flag("-FullCrashDump", false), crashed_thread, e_info, NULL);

	char symbols_kept[MAX_PATH];
	Keep_Symbol_File(symbols_kept, sizeof(symbols_kept));

	Build_Exception_Report(e_info, crashed_thread);

	bool const copied = Copy_Log_Tail();

	Exception_Printf("\r\nArtifacts\r\n---------\r\n");
	Exception_Printf("Folder        : %s\r\n", ArtifactFolder);
	Exception_Printf("minidump.dmp  : %s\r\n", dumped ? "written" : "not written");
	Exception_Printf("debug-tail.log: %s\r\n", copied ? "written" : "not written, no debug log was available");
	if (symbols_kept[0] != '\0') {
		Exception_Printf("pdb copy      : %s\r\n", symbols_kept);
	}
	Exception_Printf("\r\nPlease include this whole folder when reporting the crash.\r\n");

	char report_path[MAX_PATH];
	snprintf(report_path, sizeof(report_path), "%s\\except.txt", ArtifactFolder);

	// Written through, unlike the dump: the report is small, and it is what survives if the
	// machine is lost before the file system catches up.
	Write_Whole_File(report_path, ExceptionReport, CrashReportSink.Length,
				FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH);
}


/// <summary>
/// Takes the symbol lock for a stall capture, waiting for another holder to let go.
/// </summary>
/// <param name="wait_milliseconds">How long to wait before giving up.</param>
/// <returns>True when the lock is held and must be released with Exception_Stall_Unlock.</returns>
/// <remarks>
/// The lock is recursive, so the capture may take it again.
/// </remarks>
bool Exception_Stall_Lock(unsigned wait_milliseconds)
{
	if (!DbgHelpLockReady) {
		return(false);
	}

	ULONGLONG const deadline = GetTickCount64() + wait_milliseconds;
	while (!TryEnterCriticalSection(&DbgHelpLock)) {
		if (GetTickCount64() >= deadline) {
			return(false);
		}
		Sleep(1);
	}

	return(true);
}


/// <summary>
/// Releases the symbol lock taken by Exception_Stall_Lock.
/// </summary>
void Exception_Stall_Unlock(void)
{
	LeaveCriticalSection(&DbgHelpLock);
}


/// <summary>
/// Refreshes the module table that addresses in a stall report are named from.
/// </summary>
/// <remarks>
/// Call before the threads are captured. The snapshot allocates and can wait on the loader lock,
/// which a suspended thread may hold.
/// </remarks>
void Exception_Refresh_Module_Table(void)
{
	Guarded_Capture_Module_Table();
}


static thread_local StalledThreadType const * CapturedThread = nullptr;

/// <summary>
/// Reads from the stack copy of the thread being described, and from live memory for anything else.
/// </summary>
static BOOL CALLBACK Read_Captured_Memory(HANDLE, DWORD64 address, PVOID buffer, DWORD size, LPDWORD read)
{
	SIZE_T count = 0;
	if (CapturedThread != nullptr && Stall_Read_Captured(*CapturedThread, (DWORD_PTR)address, buffer, size)) {
		count = size;
	} else {
		ReadProcessMemory(GetCurrentProcess(), (void const *)(DWORD_PTR)address, buffer, size, &count);
	}

	*read = (DWORD)count;
	return(count == size);
}


/// <summary>
/// Reports whether a stack word could be the address after a call instruction in a loaded module.
/// </summary>
static bool Looks_Like_Return_Address(DWORD_PTR value)
{
	if (Module_For_Address(value) == NULL) {
		return(false);
	}

	BYTE before[6];
	SIZE_T count = 0;
	if (!ReadProcessMemory(GetCurrentProcess(), (void const *)(value - sizeof(before)), before, sizeof(before), &count)
				|| count != sizeof(before)) {
		return(false);
	}

	// before[5] is the last byte of the call: rel32, [disp32], register, [register+disp8], [register+disp32].
	return(before[1] == 0xE8
				|| (before[0] == 0xFF && (before[1] == 0x15 || (before[1] & 0xF8) == 0x90))
				|| (before[4] == 0xFF && (before[5] & 0xF8) == 0xD0)
				|| (before[3] == 0xFF && ((before[4] & 0xF8) == 0x50 || before[4] == 0x14)));
}


/// <summary>
/// Lists the code addresses of a captured thread, innermost first.
/// </summary>
/// <param name="symbols">True to walk with the symbol handler, which allocates. Otherwise, or when the walk finds
/// nothing past the first address, stack words that follow a call instruction are listed.</param>
/// <returns>The number of addresses written to frames, at least one.</returns>
static unsigned Walk_Captured_Stack(StalledThreadType const & thread, bool symbols, DWORD_PTR * frames, unsigned limit)
{
	unsigned count = 0;

	if (symbols && Symbols_Usable()) {
		CapturedThread = &thread;

		CONTEXT working = thread.Context;
		STACKFRAME64 frame;
		memset(&frame, 0, sizeof(frame));
		frame.AddrPC.Offset = Instruction_Pointer(&working);
		frame.AddrPC.Mode = AddrModeFlat;
		frame.AddrFrame.Offset = Frame_Pointer(&working);
		frame.AddrFrame.Mode = AddrModeFlat;
		frame.AddrStack.Offset = Stack_Pointer(&working);
		frame.AddrStack.Mode = AddrModeFlat;

		while (count < limit) {
			EnterCriticalSection(&DbgHelpLock);
			BOOL const walked = Guarded_Stack_Walk(thread.Handle, &frame, &working, Read_Captured_Memory);
			LeaveCriticalSection(&DbgHelpLock);

			if (!walked || frame.AddrPC.Offset == 0) {
				break;
			}
			frames[count++] = (DWORD_PTR)frame.AddrPC.Offset;
		}

		CapturedThread = nullptr;
	}

	if (count < 2) {
		count = 0;
		frames[count++] = Instruction_Pointer(&thread.Context);

		for (unsigned offset = 0; count < limit && offset + sizeof(DWORD_PTR) <= thread.StackLength;
					offset += sizeof(DWORD_PTR)) {
			DWORD_PTR value = 0;
			memcpy(&value, thread.StackBytes + offset, sizeof(value));
			if (Looks_Like_Return_Address(value)) {
				frames[count++] = value;
			}
		}
	}

	return(count);
}


/// <summary>
/// Reports whether a thread stopped in the part of the system that waits for other threads.
/// </summary>
static bool In_System_Wait(StalledThreadType const & thread)
{
	ModuleEntryType const * const module = Module_For_Address(Instruction_Pointer(&thread.Context));
	return(module != NULL && (_stricmp(module->Name, "ntdll.dll") == 0 || _stricmp(module->Name, "win32u.dll") == 0));
}


/// <summary>
/// Appends the critical section a waiting thread is blocked on, when one can be found on its stack.
/// </summary>
static void Append_Wait_Lock(StallCaptureType const & capture, StalledThreadType const & thread, char const * prefix)
{
	if (!In_System_Wait(thread) || !thread.HasLock) {
		return;
	}
	StallLockType const & lock = thread.Lock;

	Exception_Printf("%sCritical section 0x" ADDRESS_FORMAT "%s: ", prefix, lock.Address,
				lock.InProcessHeap ? " (process heap lock)" : "");

	if (lock.Free) {
		Exception_Printf("free");
	} else {
		Exception_Printf("held by thread 0x%04X", lock.OwnerThread);
		StalledThreadType const * const owner = Stall_Lock_Owner(capture, thread);
		if (owner != NULL && owner->Name[0] != '\0') {
			Exception_Printf(" \"%s\"", owner->Name);
		}
		Exception_Printf(", recursion %ld", lock.RecursionCount);
	}

	Exception_Printf(", %u waiting%s\r\n", lock.Waiters, lock.WakePending ? ", wake-up posted and not yet taken" : "");
}


/// <summary>
/// Appends a thread's base priority and what the scheduler had it doing.
/// </summary>
static void Append_Scheduling(StalledThreadType const & thread)
{
	Exception_Printf("base priority %d, ", thread.BasePriority);
	switch (thread.State) {
		case StallThreadStateType::RUNNING:
			Exception_Printf("running");
			break;

		case StallThreadStateType::READY:
			Exception_Printf("ready to run, but without a processor");
			break;

		case StallThreadStateType::WAITING:
			Exception_Printf("waiting");
			break;

		default:
			Exception_Printf("state unknown");
			break;
	}
}


/// <summary>
/// Appends how a thread stands: suspended by another thread, or stopped in a system wait.
/// </summary>
static void Append_Thread_State(StalledThreadType const & thread)
{
	if (thread.CpuMilliseconds != ULLONG_MAX) {
		Exception_Printf("  CPU %I64u ms", thread.CpuMilliseconds);
	}
	if (thread.State != StallThreadStateType::UNKNOWN) {
		Exception_Printf("  ");
		Append_Scheduling(thread);
	}
	if (thread.SuspendCount > 0) {
		Exception_Printf("  suspended (count %lu)", thread.SuspendCount);
	} else if (In_System_Wait(thread)) {
		Exception_Printf("  likely waiting (stopped in the system library)");
	}
}


/// <summary>
/// Returns the name of the process's priority class, as the Task Manager shows it.
/// </summary>
static char const * Priority_Class_Name(void)
{
	switch (GetPriorityClass(GetCurrentProcess())) {
		case IDLE_PRIORITY_CLASS:			return("low");
		case BELOW_NORMAL_PRIORITY_CLASS:	return("below normal");
		case NORMAL_PRIORITY_CLASS:			return("normal");
		case ABOVE_NORMAL_PRIORITY_CLASS:	return("above normal");
		case HIGH_PRIORITY_CLASS:			return("high");
		case REALTIME_PRIORITY_CLASS:		return("realtime");
		default:							return("unknown");
	}
}


/// <summary>
/// Appends how busy the PC was, how the main thread stood, and the likely cause of the stall when one can be told.
/// </summary>
static void Append_Stall_Cause(StallCaptureType const & capture, ULONGLONG busy_milliseconds, ULONGLONG stalled_milliseconds)
{
	SYSTEM_INFO system;
	GetSystemInfo(&system);
	Exception_Printf("PC load     : ");
	if (capture.BusyPercent != UINT_MAX) {
		Exception_Printf("%u%% of %lu processors during the stall", capture.BusyPercent, system.dwNumberOfProcessors);
	} else {
		Exception_Printf("unknown, %lu processors", system.dwNumberOfProcessors);
	}
	if (capture.ReadyThreads != UINT_MAX) {
		Exception_Printf(", %u threads ready to run, but without a processor", capture.ReadyThreads);
	}
	Exception_Printf("\r\nPriority    : %s; main thread ", Priority_Class_Name());
	Append_Scheduling(capture.Threads[0]);
	Exception_Printf("\r\n");
	if (capture.LiftedThreads > 0) {
		Exception_Printf("Raised      : %u threads of low priority, to normal, since the stall began\r\n", capture.LiftedThreads);
	}

	char const * cause = "not clear from the threads; see the call stack";
	switch (Stall_Cause(capture, busy_milliseconds, stalled_milliseconds)) {
		case StallCauseType::NO_PROCESSOR:
			cause = "PC overloaded, the main thread got no processor";
			break;

		case StallCauseType::OWNER_NO_PROCESSOR:
			cause = "PC overloaded, the thread that holds the lock got no processor";
			break;

		case StallCauseType::LOCK_HELD:
			cause = "another thread holds the lock";
			break;

		default:
			break;
	}
	Exception_Printf("Likely cause: %s\r\n", cause);
}


/// <summary>
/// Appends the stalled thread's address, call stack and the lock it waits on.
/// </summary>
static void Append_Stalled_Thread(StallCaptureType const & capture, bool symbols)
{
	StalledThreadType const & thread = capture.Threads[0];

	DWORD_PTR frames[MAX_FRAME_DEPTH];
	unsigned const count = Walk_Captured_Stack(thread, symbols, frames, MAX_FRAME_DEPTH);

	Append_Address(frames[0], "Stopped at  : ");
	Append_Wait_Lock(capture, thread, "Waiting on  : ");

	Exception_Printf("\r\n%s\r\n", symbols ? "Call stack (symbol handler)" : "Call stack (stack scan, possible return addresses)");
	Exception_Printf("%s\r\n", symbols ? "---------------------------" : "-------------------------------------------------");

	for (unsigned index = 0; index < count; index++) {
		Append_Address(frames[index], "  ");
	}
}


// Frames kept for each other thread in the report, the stopped address included.
#define STALL_LIST_FRAMES 6
#define STALL_LIST_SHARED_IDS 6

/// <summary>
/// Appends every thread with its top frames. Threads with the same stack and state share one entry.
/// </summary>
static void Append_Thread_List(StallCaptureType const & capture, bool symbols)
{
	Exception_Printf("\r\nThreads (%u listed", capture.Count);
	if (capture.Omitted > 0) {
		Exception_Printf(", %u more not listed", capture.Omitted);
	}
	Exception_Printf("; the watchdog thread is not included)\r\n--------------------------------------------\r\n");

	DWORD_PTR frames[STALL_MAX_THREADS][STALL_LIST_FRAMES];
	unsigned counts[STALL_MAX_THREADS];
	bool listed[STALL_MAX_THREADS];

	for (unsigned index = 0; index < capture.Count; index++) {
		listed[index] = false;
		counts[index] = (index > 0 && capture.Threads[index].Captured)
					? Walk_Captured_Stack(capture.Threads[index], symbols, frames[index], STALL_LIST_FRAMES) : 0;
	}

	for (unsigned index = 0; index < capture.Count; index++) {
		StalledThreadType const & thread = capture.Threads[index];
		if (listed[index]) {
			continue;
		}

		Exception_Printf("0x%04X", thread.Id);
		if (index == 0) {
			Exception_Printf(" (main thread, described above)");
		}
		if (thread.Name[0] != '\0') {
			Exception_Printf(" \"%s\"", thread.Name);
		}

		unsigned shared[STALL_MAX_THREADS];
		unsigned shared_count = 0;
		for (unsigned other = index + 1; counts[index] > 0 && other < capture.Count; other++) {
			if (!listed[other] && counts[other] == counts[index]
						&& (capture.Threads[other].SuspendCount > 0) == (thread.SuspendCount > 0)
						&& memcmp(frames[other], frames[index], counts[index] * sizeof(DWORD_PTR)) == 0) {
				shared[shared_count++] = other;
				listed[other] = true;
			}
		}
		if (shared_count > 0) {
			Exception_Printf(" and %u more with the same stack:", shared_count);
			for (unsigned member = 0; member < shared_count && member < STALL_LIST_SHARED_IDS; member++) {
				Exception_Printf(" 0x%04X", capture.Threads[shared[member]].Id);
			}
			if (shared_count > STALL_LIST_SHARED_IDS) {
				Exception_Printf(" ...");
			}
		}

		Append_Thread_State(thread);
		Exception_Printf("\r\n");

		if (index > 0 && !thread.Captured) {
			Exception_Printf("  <not captured>\r\n");
			continue;
		}
		for (unsigned frame = 0; frame < counts[index]; frame++) {
			Append_Address(frames[index][frame], "  ", false);
		}
		if (index > 0) {
			Append_Wait_Lock(capture, thread, "  ");
		}
	}
}


/// <summary>
/// Writes the report of a stalled process into a text buffer: the main thread in full, then every thread briefly.
/// </summary>
/// <param name="capture">The threads, as Stall_Capture_Threads left them. The main thread is first.</param>
/// <param name="busy_milliseconds">The processor time the main thread used during the stall, or ULLONG_MAX when unknown.</param>
/// <param name="stalled_milliseconds">How long the main thread went without a beat.</param>
/// <param name="symbols">True to name addresses with the symbol handler, which allocates, so no thread may be
/// suspended by the caller. False writes module offsets only and allocates no heap memory.</param>
/// <param name="text">The buffer to write into. The text is always null terminated.</param>
/// <param name="size">The size of the buffer in characters.</param>
/// <returns>True when the buffer holds text.</returns>
/// <remarks>
/// With symbols the caller must hold the symbol lock from Exception_Stall_Lock. The module table should be
/// refreshed first, since addresses are named from it.
/// </remarks>
bool Exception_Describe_Stall(StallCaptureType const * capture, ULONGLONG busy_milliseconds,
			ULONGLONG stalled_milliseconds, bool symbols, char * text, unsigned size)
{
	if (text == NULL || size == 0 || capture == NULL || capture->Count == 0 || !capture->Threads[0].Captured) {
		return(false);
	}

	text[0] = '\0';

	ReportSinkType sink = { text, size, 0 };
	ReportSinkType * const previous = ThreadReportSink;
	ThreadReportSink = &sink;
	ThreadSymbolsOff = !symbols;

	__try {
		Exception_Printf("Thread      : 0x%04X (main thread)\r\n", capture->Threads[0].Id);

		SYSTEMTIME link_time;
		if (Get_Link_Time(&link_time)) {
			Exception_Printf("Linked      : %04u-%02u-%02u %02u:%02u:%02u UTC\r\n",
						link_time.wYear, link_time.wMonth, link_time.wDay,
						link_time.wHour, link_time.wMinute, link_time.wSecond);
		}
		Append_Symbol_File_Id();
		Append_Wine_Host();

		Append_Stall_Load(busy_milliseconds, stalled_milliseconds);
		Append_Stall_Cause(*capture, busy_milliseconds, stalled_milliseconds);
		Append_Stalled_Thread(*capture, symbols);
		Append_Thread_List(*capture, symbols);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		Exception_Printf("  <the report faulted here and is cut short>\r\n");
	}

	ThreadSymbolsOff = false;
	ThreadReportSink = previous;

	return(sink.Length > 0);
}


/// <summary>
/// Creates the folder for a stall's artifacts, named for the time and the process.
/// </summary>
/// <param name="folder">Receives the folder's path, or an empty string when no folder was created.</param>
/// <param name="folder_size">The size of the folder buffer in characters.</param>
/// <returns>True when the folder was created. Allocates no heap memory.</returns>
bool Exception_Create_Stall_Folder(char * folder, unsigned folder_size)
{
	if (folder == NULL || folder_size == 0) {
		return(false);
	}

	folder[0] = '\0';

	SYSTEMTIME now;
	GetLocalTime(&now);

	char root[MAX_PATH];
	Exceptions_Root(root, sizeof(root));
	CreateDirectoryA(root, NULL);

	Exception_Folder_Path(folder, folder_size, root, "exception-hang-", now);

	if (!CreateDirectoryA(folder, NULL)) {
		folder[0] = '\0';
		return(false);
	}

	return(true);
}


/// <summary>
/// Writes stall.txt in a stall's folder, replacing an earlier version.
/// </summary>
/// <param name="text">The report, as Exception_Describe_Stall wrote it.</param>
/// <param name="status">A line saying what became of the minidump, written after the report.</param>
/// <returns>True when the file was written. Allocates no heap memory.</returns>
bool Exception_Write_Stall_Report(char const * folder, char const * text, char const * status)
{
	char report_path[MAX_PATH];
	snprintf(report_path, sizeof(report_path), "%s\\stall.txt", folder);

	return(Write_Whole_File(report_path, text, (DWORD)strlen(text), FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH,
				status, (DWORD)strlen(status)));
}


/// <summary>
/// Writes a stall's minidump into its folder.
/// </summary>
/// <param name="status">Receives the line for stall.txt that says what became of the dump.</param>
/// <param name="error">Receives the reason the dump was not written, or zero. May be null.</param>
/// <returns>True when the minidump was written.</returns>
/// <remarks>
/// The caller must hold the symbol lock. The dump is skipped, as with a crash, while the symbol handler is
/// starting up. The writer suspends the other threads and allocates, so a thread that holds the heap lock when
/// it is suspended stops it for good; the caller writes stall.txt before the dump starts for that reason. A dump
/// that fails part way can leave a partial minidump.dmp, which the status line names.
/// </remarks>
bool Exception_Write_Stall_Dump(char const * folder, char * status, unsigned status_size, DWORD * error)
{
	if (error != NULL) {
		*error = 0;
	}

	// A stall raises no exception, so the dump has no exception record.
	char dump_path[MAX_PATH];
	snprintf(dump_path, sizeof(dump_path), "%s\\minidump.dmp", folder);
	DWORD dump_error = 0;
	bool const dumped = Write_Mini_Dump(dump_path, false, 0, NULL, &dump_error);
	if (error != NULL) {
		*error = dump_error;
	}

	if (dumped) {
		snprintf(status, status_size, "Minidump    : written\r\n");
	} else if (dump_error == 0) {
		snprintf(status, status_size, "Minidump    : not written, because the symbol handler was still starting\r\n");
	} else {
		snprintf(status, status_size, "Minidump    : not written, error 0x%08lX; a partial file may remain\r\n", dump_error);
	}

	char symbols_kept[MAX_PATH];
	size_t const used = strlen(status);
	if (Keep_Symbol_File(symbols_kept, sizeof(symbols_kept)) && used < status_size) {
		snprintf(status + used, status_size - used, "pdb copy    : %s\r\n", symbols_kept);
	}

	return(dumped);
}


/// <summary>
/// Handles the messages for the exception report dialog.
/// </summary>
static INT_PTR CALLBACK Exception_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM)
{
	switch (message) {
		case WM_INITDIALOG:
		{
			// A fixed pitch face is what lets the register columns and the stack dump line up.
			// The font is deliberately never freed; the process ends with this dialog.
			HDC const dc = GetDC(window);
			int const height = -MulDiv(9, GetDeviceCaps(dc, LOGPIXELSY), 72);
			ReleaseDC(window, dc);

			HFONT const font = CreateFont(height, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
						DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
						FIXED_PITCH | FF_MODERN, "Consolas");
			if (font != NULL) {
				SendDlgItemMessage(window, IDC_EXCEPTION_DETAILS, WM_SETFONT, (WPARAM)font, TRUE);
			}

			// Both buttons are for whoever debugs the game.
			if (!IsDebuggerPresent()) {
				ShowWindow(GetDlgItem(window, IDC_EXCEPTION_DEBUG), SW_HIDE);
				if (!Options.DebugMode) {
					ShowWindow(GetDlgItem(window, IDC_EXCEPTION_FULLDUMP), SW_HIDE);
				}
			}

			SetDlgItemText(window, IDC_EXCEPTION_FOLDER, ArtifactFolder);
			SetDlgItemText(window, IDC_EXCEPTION_DETAILS,
						ExceptionReportFinished ? ExceptionReport : "The report could not be generated.");

			RECT work;
			RECT self;
			if (SystemParametersInfo(SPI_GETWORKAREA, 0, &work, 0) && GetWindowRect(window, &self)) {
				SetWindowPos(window, HWND_TOP,
							work.left + ((work.right - work.left) - (self.right - self.left)) / 2,
							work.top + ((work.bottom - work.top) - (self.bottom - self.top)) / 2,
							0, 0, SWP_NOSIZE | SWP_NOZORDER);
			}

			SetForegroundWindow(window);
			SetFocus(GetDlgItem(window, IDC_EXCEPTION_QUIT));

			// False because the focus above is deliberate and the dialog manager would
			// otherwise put it back on the first control.
			return(FALSE);
		}

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDC_EXCEPTION_FULLDUMP:
				{
					EnableWindow(GetDlgItem(window, IDC_EXCEPTION_FULLDUMP), FALSE);
					HCURSOR const previous = SetCursor(LoadCursor(NULL, IDC_WAIT));

					snprintf(FullDumpPath, sizeof(FullDumpPath), "%s\\fulldump.dmp", ArtifactFolder);
					bool const written = Write_Mini_Dump(FullDumpPath, true, CrashedThreadId, &SavedPointers, NULL);

					SetCursor(previous);
					SetDlgItemText(window, IDC_EXCEPTION_FULLDUMP, written ? "Dump saved" : "Dump failed");
					return(TRUE);
				}

				case IDC_EXCEPTION_DEBUG:
					EndDialog(window, IDC_EXCEPTION_DEBUG);
					return(TRUE);

				case IDC_EXCEPTION_QUIT:
				case IDOK:
				case IDCANCEL:
					EndDialog(window, IDC_EXCEPTION_QUIT);
					return(TRUE);

				default:
					break;
			}
			break;

		default:
			break;
	}

	return(FALSE);
}


/// <summary>
/// Breaks into an attached debugger, and does nothing when there is none.
/// </summary>
static void Guarded_Debug_Break(void)
{
	__try {
		__debugbreak();
	} __except (EXCEPTION_EXECUTE_HANDLER) {
	}
}


/// <summary>
/// Puts the game window out of the way so that the report can be seen and read.
/// </summary>
/// <remarks>
/// The presenter never changes the display mode, so there is no mode to restore and no
/// renderer call worth making from a crashed process. What does have to be undone is the
/// captured cursor and a full screen window covering the report.
/// </remarks>
static void Release_Display(void)
{
	ClipCursor(NULL);

	if (!WindowedMode && MainWindow != NULL) {
		// Asynchronous because the thread that owns the window is parked in the filter and
		// will never answer a message. The dialog is topmost, so this only tidies up behind.
		ShowWindowAsync(MainWindow, SW_MINIMIZE);
	}
}


/// <summary>
/// Tells the player that the handler crashed while reporting a crash.
/// </summary>
static void Show_Recursion_Notice(void)
{
	char message[MAX_PATH + 256];

	if (ArtifactFolder[0] != '\0') {
		snprintf(message, sizeof(message),
					"The game crashed again while reporting a crash.\n\nWhatever was saved is in:\n%s",
					ArtifactFolder);
	} else {
		snprintf(message, sizeof(message),
					"The game crashed again while reporting a crash, before anything could be saved.");
	}

	if (!AutoTest_Active()) {
		MessageBoxA(NULL, message, "OpenYR", MB_OK | MB_ICONSTOP | MB_SYSTEMMODAL | MB_SETFOREGROUND);
	}
}


/// <summary>
/// Shows the report to the player and ends the process the way they choose.
/// </summary>
[[noreturn]] static void Show_Exception_Dialog(void)
{
	Release_Display();

	// An unattended test run ends without a dialog that would take the foreground; the report is saved.
	if (AutoTest_Active()) {
		Terminate_Now();
	}

	INT_PTR const result = DialogBoxParam(ProgramInstance, MAKEINTRESOURCE(IDD_EXCEPTION), NULL,
				Exception_Dialog_Proc, 0);

	if (result == -1) {
		char message[MAX_PATH + 256];
		snprintf(message, sizeof(message),
					"OpenYR crashed and has to close.\n\nA report was saved to:\n%s\n\n"
					"The next time OpenYR starts, it asks whether to send the report.", ArtifactFolder);
		MessageBoxA(NULL, message, "OpenYR", MB_OK | MB_ICONSTOP | MB_SYSTEMMODAL | MB_SETFOREGROUND);
	} else if (result == IDC_EXCEPTION_DEBUG) {
		Guarded_Debug_Break();
	}

	Terminate_Now();
}


/// <summary>
/// Copies the crashing thread's machine state somewhere it will outlive that thread.
/// </summary>
static void Save_Machine_State(EXCEPTION_POINTERS * e_info, DWORD self)
{
	CrashedThreadId = self;

	SavedRecord = *e_info->ExceptionRecord;
	SavedContext = *e_info->ContextRecord;
	SavedPointers.ExceptionRecord = &SavedRecord;
	SavedPointers.ContextRecord = &SavedContext;
}


/// <summary>
/// Writes the artifacts on the crashing thread, for the crashes the dumper cannot take.
/// </summary>
/// <remarks>
/// This runs inside an exception filter, where a nested fault cannot be caught by anything the
/// filter goes on to call, so the guards in the report are inert here. The latch the filter
/// checks on entry is what ends a fault taken in this state.
/// </remarks>
[[noreturn]] static void Handle_Crash_Inline(EXCEPTION_POINTERS * e_info, DWORD self)
{
	DumpingThreadId.store(self);
	Save_Machine_State(e_info, self);

	Write_Crash_Artifacts(&SavedPointers, self);

	DumpingThreadId.store(0);

	Show_Exception_Dialog();
}


/// <summary>
/// Hands the crash to the dumper thread and waits for it to finish.
/// </summary>
[[noreturn]] static void Handle_Crash_Handoff(EXCEPTION_POINTERS * e_info, DWORD self)
{
	Save_Machine_State(e_info, self);

	SetEvent(DumperWakeEvent);

	// The wait is bounded so that a dumper wedged inside the symbol handler ends the process
	// instead of hanging it. Retrying the work here would only block on the lock it holds.
	if (WaitForSingleObject(ArtifactsWrittenEvent, DUMPER_TIMEOUT_MS) != WAIT_OBJECT_0) {
		Terminate_Now();
	}

	// The artifacts are safe, and the dumper owns the dialog and the exit from here.
	for (;;) {
		SuspendThread(GetCurrentThread());
		Sleep(1000);
	}
}


/// <summary>
/// Reports every unhandled exception in the process.
/// </summary>
/// <param name="e_info">The machine state at the point of the fault.</param>
/// <returns>Only returns to let a debugger or the operating system take the exception.</returns>
static LONG CALLBACK Exception_Filter(EXCEPTION_POINTERS * e_info)
{
	DWORD const code = e_info->ExceptionRecord->ExceptionCode;
	DWORD const self = GetCurrentThreadId();

	// None of these is a crash. Letting one take the gate below would leave the handler spent
	// for the fault that matters.
	if (code == EXCEPTION_BREAKPOINT || code == EXCEPTION_SINGLE_STEP || code == MS_VC_THREAD_NAME_EXCEPTION) {
		return(EXCEPTION_CONTINUE_SEARCH);
	}

	// Reached when the report itself faults while running inline, where its guards cannot
	// catch anything. The minidump is already written by this point.
	if (DumpingThreadId.load() == self) {
		Terminate_Now();
	}

	DWORD expected = 0;
	if (FirstCrashThreadId.compare_exchange_strong(expected, self)) {
		HangWatchCrashing.store(true);
		GetLocalTime(&CrashTime);

		// The dumper cannot wait for itself, so a first crash on it is reported in place, as
		// is any crash from before it was running.
		if (self == DumperThreadId.load() || DumperThread == NULL
					|| WaitForSingleObject(DumperThread, 0) == WAIT_OBJECT_0) {
			Handle_Crash_Inline(e_info, self);
		}

		Handle_Crash_Handoff(e_info, self);
	}

	if (expected == self || self == DumperThreadId.load()) {
		// The owner of the report faulted again, in code no guard covers. Degrade rather than
		// start the whole report over.
		if (RecursionCount.fetch_add(1) == 0) {
			Show_Recursion_Notice();
		}
		Terminate_Now();
	}

	// Another thread faulted while the first crash is being reported. Park it: the winner owns
	// the exit, and letting this one run would race the report it is part of.
	SuspendThread(GetCurrentThread());
	Debug_Log_Settle(LOG_SETTLE_WAIT_MILLISECONDS);
	ExitProcess(EXIT_FAILURE);

	return(EXCEPTION_CONTINUE_SEARCH);
}


/// <summary>
/// Raises an OpenTS exception so that a runtime callback is reported like any other crash.
/// </summary>
/// <param name="code">The OpenTS exception code to raise.</param>
/// <param name="message">Text describing what went wrong, copied into static storage.</param>
[[noreturn]] static void Raise_Engine_Exception(DWORD code, char const * message)
{
	if (message != NULL) {
		strncpy(PendingMessage, message, sizeof(PendingMessage) - 1);
		PendingMessage[sizeof(PendingMessage) - 1] = '\0';
	} else {
		PendingMessage[0] = '\0';
	}

	ULONG_PTR const argument = (ULONG_PTR)PendingMessage;
	RaiseException(code, EXCEPTION_NONCONTINUABLE, 1, &argument);

	Terminate_Now();
}


static void __cdecl Purecall_Handler(void)
{
	Raise_Engine_Exception(EXCEPTION_OPENTS_PURECALL, "A pure virtual function was called.");
}


static void Terminate_Handler(void)
{
	Raise_Engine_Exception(EXCEPTION_OPENTS_TERMINATE, "The C++ runtime called terminate.");
}


static void __cdecl Abort_Handler(int)
{
	Raise_Engine_Exception(EXCEPTION_OPENTS_TERMINATE, "The C runtime aborted the process.");
}


static void __cdecl Invalid_Parameter_Handler(wchar_t const * expression, wchar_t const * function,
			wchar_t const * file, unsigned int line, uintptr_t)
{
	char message[512];

	snprintf(message, sizeof(message), "Invalid argument to %ls at %ls:%u (%ls)",
				(function != NULL) ? function : L"a C runtime function",
				(file != NULL) ? file : L"unknown",
				line,
				(expression != NULL) ? expression : L"no expression");

	Raise_Engine_Exception(EXCEPTION_OPENTS_INVALID_PARAMETER, message);
}


/// <summary>
/// Removes everything below a directory, then the directory itself.
/// </summary>
/// <param name="path">The directory to remove.</param>
/// <param name="depth">Recursion budget, so that a link loop cannot walk forever.</param>
static void Remove_Directory_Tree(char const * path, unsigned depth)
{
	if (depth == 0) {
		return;
	}

	char pattern[MAX_PATH];
	snprintf(pattern, sizeof(pattern), "%s\\*", path);

	WIN32_FIND_DATAA found;
	HANDLE const search = FindFirstFileA(pattern, &found);

	if (search != INVALID_HANDLE_VALUE) {
		do {
			if (strcmp(found.cFileName, ".") == 0 || strcmp(found.cFileName, "..") == 0) {
				continue;
			}

			char child[MAX_PATH];
			snprintf(child, sizeof(child), "%s\\%s", path, found.cFileName);

			if ((found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
				Remove_Directory_Tree(child, depth - 1);
			} else {
				SetFileAttributesA(child, FILE_ATTRIBUTE_NORMAL);
				DeleteFileA(child);
			}
		} while (FindNextFileA(search, &found));

		FindClose(search);
	}

	RemoveDirectoryA(path);
}


/// <summary>
/// Deletes artifact folders older than the retention period.
/// </summary>
/// <remarks>
/// The logger's own pruning only considers files, so the folders this subsystem writes need a
/// sweep of their own.
/// </remarks>
static void Prune_Old_Artifact_Folders(void)
{
	SYSTEMTIME now;
	FILETIME now_stamp;

	GetSystemTime(&now);
	if (!SystemTimeToFileTime(&now, &now_stamp)) {
		return;
	}

	unsigned __int64 const stamp = ((unsigned __int64)now_stamp.dwHighDateTime << 32) | now_stamp.dwLowDateTime;
	unsigned __int64 const span = 10000000ULL * 60 * 60 * 24 * EXCEPTION_FOLDER_DAYS;
	if (stamp <= span) {
		return;
	}

	unsigned __int64 const cutoff = stamp - span;

	char root[MAX_PATH];
	Exceptions_Root(root, sizeof(root));

	char pattern[MAX_PATH];
	snprintf(pattern, sizeof(pattern), "%s\\exception-*", root);

	WIN32_FIND_DATAA found;
	HANDLE const search = FindFirstFileA(pattern, &found);
	if (search == INVALID_HANDLE_VALUE) {
		return;
	}

	do {
		if ((found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
			continue;
		}
		if (strcmp(found.cFileName, ".") == 0 || strcmp(found.cFileName, "..") == 0) {
			continue;
		}

		unsigned __int64 const written = ((unsigned __int64)found.ftLastWriteTime.dwHighDateTime << 32)
					| found.ftLastWriteTime.dwLowDateTime;
		if (written >= cutoff) {
			continue;
		}

		char folder[MAX_PATH];
		snprintf(folder, sizeof(folder), "%s\\%s", root, found.cFileName);
		Remove_Directory_Tree(folder, 8);
	} while (FindNextFileA(search, &found));

	FindClose(search);
}


/// <summary>
/// Waits for a crash, then writes the artifacts and presents the report.
/// </summary>
/// <remarks>
/// The report runs here rather than on the thread that crashed because a fault taken inside an
/// exception filter cannot be caught by anything the filter goes on to call. On its own thread
/// every guard in the report works, and its untouched stack survives a stack overflow.
/// </remarks>
static DWORD WINAPI Dumper_Thread_Proc(LPVOID)
{
	// Published before anything that can fault, so that a crash in this thread's own setup is
	// still recognized as the dumper crashing rather than handed to it.
	DumperThreadId.store(GetCurrentThreadId());

	ULONG guarantee = EXCEPTION_STACK_GUARANTEE;
	SetThreadStackGuarantee(&guarantee);

	if (TestDumperFault) {
		*(volatile int *)16 = 1;
	}

	Prune_Old_Artifact_Folders();

	for (;;) {
		if (WaitForSingleObject(DumperWakeEvent, INFINITE) != WAIT_OBJECT_0) {
			continue;
		}

		__try {
			Write_Crash_Artifacts(&SavedPointers, CrashedThreadId);
		} __except (EXCEPTION_EXECUTE_HANDLER) {
		}

		SetEvent(ArtifactsWrittenEvent);
		Show_Exception_Dialog();
	}
}


/// <summary>
/// Prepares the symbol handler while the process is still healthy.
/// </summary>
/// <remarks>
/// Doing this at crash time would need the loader lock, which the crash may have interrupted
/// another thread holding. The search path is the executable's own directory because the
/// working directory changes during startup and the player chooses where to launch from.
/// </remarks>
static void Initialize_Symbols(void)
{
	SymbolState.store(SymbolStateType::Initializing);

	SymSetOptions(SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES | SYMOPT_UNDNAME
				| SYMOPT_OMAP_FIND_NEAREST | SYMOPT_FAIL_CRITICAL_ERRORS | SYMOPT_NO_PROMPTS);

	if (!SymInitialize(GetCurrentProcess(), ExecutableDirectory, TRUE)) {
		SymbolState.store(SymbolStateType::Uninitialized);
		return;
	}

	// Deferred loading means the executable's own symbols are not read until something asks
	// for them, and only a lookup asks. Resolving one address now both loads them off the
	// crash path and settles whether they are there at all.
	DWORD_PTR const probe = (DWORD_PTR)&Initialize_Symbols;

	char storage[sizeof(SYMBOL_INFO) + 256];
	memset(storage, 0, sizeof(storage));

	SYMBOL_INFO * const symbol = (SYMBOL_INFO *)storage;
	symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
	symbol->MaxNameLen = 255;

	DWORD64 offset = 0;
	SymFromAddr(GetCurrentProcess(), (DWORD64)probe, &offset, symbol);

	IMAGEHLP_MODULE64 module;
	memset(&module, 0, sizeof(module));
	module.SizeOfStruct = sizeof(module);

	if (SymGetModuleInfo64(GetCurrentProcess(), (DWORD64)probe, &module)) {
		SymbolsVerified = (module.SymType == SymPdb);
	}

	SymbolState.store(SymbolStateType::Ready);
}


/// <summary>
/// Records the paths the exception path is not allowed to look up for itself.
/// </summary>
static void Cache_Executable_Paths(void)
{
	if (GetModuleFileNameA(NULL, ExecutablePath, sizeof(ExecutablePath)) == 0) {
		ExecutablePath[0] = '\0';
	}

	strncpy(ExecutableDirectory, ExecutablePath, sizeof(ExecutableDirectory) - 1);
	ExecutableDirectory[sizeof(ExecutableDirectory) - 1] = '\0';

	char * const separator = strrchr(ExecutableDirectory, '\\');
	if (separator != NULL) {
		*separator = '\0';
	} else {
		strcpy(ExecutableDirectory, ".");
	}
}


/// <summary>
/// Installs the crash reporting subsystem. Call this first, before anything else in WinMain.
/// </summary>
void Install_Exception_Handler(void)
{
	// The handler chain goes on before anything that can fail, so that the rest of this
	// function is covered by it. Until the symbol handler and the dumper below are up, a crash
	// is reported without them rather than not reported at all.
	// With -ExceptionHandler=no, as with Phobos, a crash is left to Windows.
	if (Launch_Flag("-ExceptionHandler", true)) {
		SetUnhandledExceptionFilter(Exception_Filter);
		_set_purecall_handler(Purecall_Handler);
		_set_invalid_parameter_handler(Invalid_Parameter_Handler);
		std::set_terminate(Terminate_Handler);

		// Left alone, abort ends the process through a fast fail that is designed to bypass every
		// user mode handler, so an aborted run would report nothing at all. Turning that off makes
		// it raise the signal instead, which this subsystem can report on.
		_set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
		signal(SIGABRT, Abort_Handler);
	}

	MainThreadId = GetCurrentThreadId();

	InitializeCriticalSection(&DbgHelpLock);
	DbgHelpLockReady = true;

	Cache_Executable_Paths();

	// A stack overflow is reported from the little that is left of the stack that overflowed,
	// so the handler needs guaranteed room to run in. Only threads that ask for it get it,
	// which is why an overflow on a worker or an operating system callback thread is reported
	// on a best effort basis.
	ULONG guarantee = EXCEPTION_STACK_GUARANTEE;
	SetThreadStackGuarantee(&guarantee);

	char test[32];
	if (GetEnvironmentVariableA("OPENTS_EXCEPTION_TEST", test, sizeof(test)) != 0) {
		TestDumperFault = (strcmp(test, "dumperinit") == 0);

		if (strcmp(test, "syminit") == 0) {
			// Faulting here proves the filter reports without the symbol handler, which is
			// the state every crash during this function is reported in.
			SymbolState.store(SymbolStateType::Initializing);
			*(volatile int *)16 = 1;
		}
	}

	SymbolState.store(SymbolStateType::Initializing);
	SymbolThread = CreateThread(NULL, 0, [](LPVOID) -> DWORD {
		SymbolThreadId.store(GetCurrentThreadId());
		Initialize_Symbols();
		return(0);
	}, NULL, 0, NULL);
	if (SymbolThread == NULL) {
		Initialize_Symbols();
	}

	// Primed because the first call allocates, and the report cannot afford to.
	Version_Name();

	// Both events exist before the thread does, so that a published thread id also means its
	// handoff is ready to use.
	DumperWakeEvent = CreateEvent(NULL, FALSE, FALSE, NULL);
	ArtifactsWrittenEvent = CreateEvent(NULL, TRUE, FALSE, NULL);

	if (DumperWakeEvent != NULL && ArtifactsWrittenEvent != NULL) {
		DumperThread = CreateThread(NULL, 256 * 1024, Dumper_Thread_Proc, NULL, 0, NULL);
	}
}


/// <summary>
/// Records where the debug log is, so that a crash can copy it without asking the logger.
/// </summary>
/// <param name="path">The log file's full path.</param>
void Exception_Register_Log_File(char const * path)
{
	if (path == NULL) {
		RegisteredLogFile[0] = '\0';
		return;
	}

	strncpy(RegisteredLogFile, path, sizeof(RegisteredLogFile) - 1);
	RegisteredLogFile[sizeof(RegisteredLogFile) - 1] = '\0';
}


/// <summary>
/// Records which test fault the launch options asked for.
/// </summary>
/// <param name="mode">The name of the fault to raise.</param>
void Exception_Set_Test_Mode(char const * mode)
{
	if (mode == NULL) {
		TestMode[0] = '\0';
		return;
	}

	strncpy(TestMode, mode, sizeof(TestMode) - 1);
	TestMode[sizeof(TestMode) - 1] = '\0';
}


static DWORD WINAPI Test_Worker_Thread(LPVOID)
{
	*(volatile int *)16 = 1;
	return(0);
}


static void CALLBACK Test_Timer_Callback(UINT, UINT, DWORD_PTR, DWORD_PTR, DWORD_PTR)
{
	*(volatile int *)16 = 1;
}


// Exhausting the stack is the whole point of this one, so the compiler's warning about it is
// not news here.
#pragma warning(push)
#pragma warning(disable : 4717)
static unsigned Test_Recurse(unsigned depth)
{
	// Volatile so that the recursion survives optimization and actually consumes the stack.
	volatile char block[4096];
	block[0] = (char)depth;

	return(Test_Recurse(depth + 1) + block[0]);
}
#pragma warning(pop)


class TestPureBaseClass
{
	public:
		TestPureBaseClass(void);
		virtual ~TestPureBaseClass(void) {}
		virtual void Call_It(void) = 0;
};


// Out of line and never inlined, so that the call has to go through the virtual table. While
// the base constructor runs, that slot still holds the runtime's pure call handler.
static __declspec(noinline) void Invoke_Pure_Call(TestPureBaseClass * object)
{
	object->Call_It();
}


TestPureBaseClass::TestPureBaseClass(void)
{
	Invoke_Pure_Call(this);
}


class TestPureDerivedClass : public TestPureBaseClass
{
	public:
		virtual void Call_It(void) override {}
};


/// <summary>
/// Raises the requested test fault, for the faults that need nothing but a running process.
/// </summary>
void Exception_Run_Immediate_Test(void)
{
	if (TestMode[0] == '\0') {
		return;
		}

	if (stricmp(TestMode, "av-read") == 0) {
		volatile int const value = *(volatile int *)16;
		(void)value;

	} else if (stricmp(TestMode, "av-write") == 0) {
		*(volatile int *)16 = 1;

	} else if (stricmp(TestMode, "stack") == 0) {
		Test_Recurse(0);

	} else if (stricmp(TestMode, "purecall") == 0) {
		TestPureDerivedClass instance;

	} else if (stricmp(TestMode, "terminate") == 0) {
		std::terminate();

	} else if (stricmp(TestMode, "invalidparam") == 0) {
		char target[4];
		strcpy_s(target, 0, "longer than the buffer");

	} else if (stricmp(TestMode, "fatal") == 0) {
		Fatal("Requested test failure %d.", 1);

	} else if (stricmp(TestMode, "worker") == 0) {
		HANDLE const thread = CreateThread(NULL, 0, Test_Worker_Thread, NULL, 0, NULL);
		if (thread != NULL) {
			WaitForSingleObject(thread, INFINITE);
	}

	} else if (stricmp(TestMode, "sectionfault") == 0) {
		TestSectionFault = true;
		*(volatile int *)16 = 1;
	}
}


// SDL owns the window procedure, so the test hooks it to fault inside its dispatch.
static LRESULT CALLBACK Test_Window_Procedure(HWND window, UINT message, WPARAM wparam, LPARAM lparam, UINT_PTR, DWORD_PTR)
{
	if (message == WM_EXCEPTION_TEST) {
		Exception_Wndproc_Test_Fault();
		return(0);
	}
	return(DefSubclassProc(window, message, wparam, lparam));
}


/// <summary>
/// Raises the requested test fault, for the faults that need a window to happen inside.
/// </summary>
void Exception_Run_Post_Window_Test(void)
{
	if (stricmp(TestMode, "wndproc") == 0) {
		SetWindowSubclass(MainWindow, Test_Window_Procedure, 1, 0);
		PostMessage(MainWindow, WM_EXCEPTION_TEST, 0, 0);

	} else if (stricmp(TestMode, "timer") == 0) {
		timeSetEvent(200, 10, Test_Timer_Callback, 0, TIME_ONESHOT);
	}
}


/// <summary>
/// Faults inside window procedure dispatch, which the operating system unwinds differently.
/// </summary>
void Exception_Wndproc_Test_Fault(void)
{
	*(volatile int *)16 = 1;
}

#else

void Install_Exception_Handler(void)
{
}


void Exception_Register_Log_File(char const *)
{
}


bool Describe_Code_Address(void const *, char * buffer, unsigned size)
{
	if (buffer != NULL && size != 0) {
		buffer[0] = '\0';
	}

	return(false);
}


void Exception_Set_Test_Mode(char const *)
{
}


void Exception_Run_Immediate_Test(void)
{
}


void Exception_Run_Post_Window_Test(void)
{
}


void Exception_Wndproc_Test_Fault(void)
{
}

#endif

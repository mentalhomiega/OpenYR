/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "syncrechook.h"

#include "_rtti.h"
#include "abstract.h"
#include "anim.h"
#include "animtype.h"
#include "coord.h"
#include "event.h"
#include "face.h"
#include "fnv.h"
#include "gamedirs.h"
#include "globals.h"
#include "mission.h"
#include "object.h"
#include "random.h"
#include "scenario.h"
#include "except.h"
#include "session.h"
#include "win.h"
#include "dbgprint.h"

#include <set>


static uintptr_t ModuleBase = 0;
static uint32_t ModuleSize = 0;
static uint64_t MapImageBase = 0;

// Word-wise hash of the scenario draws (value and call site) since the last SYNC_DRAWS line; see Draw_Digest_Mix.
static uint32_t Scenario_Draw_Digest = FNV_BASIS;
static unsigned Scenario_Draw_Count = 0;


static uint32_t Sync_Caller_RVA(uintptr_t caller)
{
	if (ModuleBase != 0 && caller >= ModuleBase && caller < ModuleBase + ModuleSize) {
		uint32_t const rva = (uint32_t)(caller - ModuleBase);
		// The flag bit is only free because the image is far smaller than two gigabytes, so an
		// offset that reached it would be read back as an address outside the image.
		if ((rva & SYNC_CALLER_EXTERN) == 0) {
			return(rva);
		}
	}
	// The image is large address aware, so an address outside it can carry the flag bit itself
	// and loses it here. Such an address only says the call came from elsewhere.
	return(SYNC_CALLER_EXTERN | ((uint32_t)caller & ~SYNC_CALLER_EXTERN));
}


static bool OutsideLogicCheck = false;
static bool InFrameLogic = false;
static std::set<uint64_t> OutsideLogicSeen;


void Sync_Check_Outside_Logic(bool on)
{
	OutsideLogicCheck = on;
	OutsideLogicSeen.clear();
}


void Sync_Enter_Frame_Logic(void)
{
	InFrameLogic = true;
}


void Sync_Leave_Frame_Logic(void)
{
	InFrameLogic = false;
}


static void Note_Outside_Logic(char const * what, uint32_t rva)
{
	if (!OutsideLogicCheck || InFrameLogic) {
		return;
	}
	if (OutsideLogicSeen.insert(((uint64_t)(uintptr_t)what << 32) | rva).second) {
		char caller[256];
		Sync_Format_Caller(caller, sizeof(caller), rva);
		DebugString("AUTOTEST syncrec outside frame logic: %s at frame %d from %s\n", what, Frame, caller);
	}
}


// One description per call site rather than per entry: a report holds thousands of entries drawn
// from a few dozen sites, and each lookup takes the symbol handler's lock.
namespace {
	struct CallerTextType {
		uint32_t Rva;
		bool Known;
		char Text[192];
	};

	CallerTextType CallerTexts[256];
	unsigned CallerTextCount = 0;
}


/// <summary>
/// Reads the image base the linker wrote this build's map file against. The loader rewrites that
/// field in the mapped header whenever it relocates the image, which address space layout
/// randomization makes the normal case, so the answer only survives in the file itself.
/// </summary>
/// <returns>The preferred base, or zero when the header could not be read.</returns>
static uint64_t Sync_Preferred_Image_Base(void)
{
	std::string const path = Executable_Path();
	if (path.empty()) {
		return(0);
	}

	HANDLE const file = CreateFile(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
					nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (file == INVALID_HANDLE_VALUE) {
		return(0);
	}

	uint64_t base = 0;
	IMAGE_DOS_HEADER dos = {};
	DWORD read = 0;

	if (ReadFile(file, &dos, sizeof(dos), &read, nullptr) && read == sizeof(dos)
		&& dos.e_magic == IMAGE_DOS_SIGNATURE
		&& SetFilePointer(file, dos.e_lfanew, nullptr, FILE_BEGIN) != INVALID_SET_FILE_POINTER) {

		IMAGE_NT_HEADERS nt = {};
		if (ReadFile(file, &nt, sizeof(nt), &read, nullptr) && read == sizeof(nt)
			&& nt.Signature == IMAGE_NT_SIGNATURE
			&& nt.OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR_MAGIC) {

			base = nt.OptionalHeader.ImageBase;
		}
	}

	CloseHandle(file);

	return(base);
}


static char const * Sync_Describe_Caller(uint32_t rva)
{
	for (unsigned i = 0; i < CallerTextCount; i++) {
		if (CallerTexts[i].Rva == rva) {
			return(CallerTexts[i].Known ? CallerTexts[i].Text : nullptr);
		}
	}

	if (CallerTextCount >= ARRAY_SIZE(CallerTexts) || ModuleBase == 0) {
		return(nullptr);
	}

	CallerTextType & entry = CallerTexts[CallerTextCount];
	entry.Rva = rva;
	entry.Text[0] = '\0';

	// The recorded address is the instruction after the call, which can belong to the next line
	// or, for a call in tail position, the next function.
	entry.Known = Describe_Code_Address((void const *)(ModuleBase + rva - 1),
					entry.Text, sizeof(entry.Text));

	CallerTextCount++;

	return(entry.Known ? entry.Text : nullptr);
}


// Mixes one whole 32-bit word into the draw digest. The word is XORed in at once, not byte by byte as FNV-1a does.
static uint32_t Draw_Digest_Mix(uint32_t digest, uint32_t word)
{
	return((digest ^ word) * FNV_PRIME);
}


void Sync_Record_Random_Impl(Random2Class const & gen, int value, int minval, int maxval, bool ranged, uintptr_t caller)
{
	SyncRandomEntryType entry {};
	entry.Frame = Frame;
	entry.Caller = Sync_Caller_RVA(caller);
	entry.Index1 = gen.Index_1();
	entry.Index2 = gen.Index_2();
	entry.Value = value;
	entry.Min = minval;
	entry.Max = maxval;
	entry.Kind = (Scen != nullptr && &gen == &Scen->RandomNumber) ? SYNC_RANDOM_CRITICAL : SYNC_RANDOM_NONCRITICAL;
	entry.Shape = ranged ? SYNC_DRAW_RANGED : (SyncRecorder.In_Ranged_Draw() ? SYNC_DRAW_INNER : SYNC_DRAW_PLAIN);
	if (entry.Kind == SYNC_RANDOM_CRITICAL) {
		Scenario_Draw_Digest = Draw_Digest_Mix(Scenario_Draw_Digest, (uint32_t)value);
		Scenario_Draw_Digest = Draw_Digest_Mix(Scenario_Draw_Digest, entry.Caller);
		Scenario_Draw_Count++;
	}
	SyncRecorder.Add_Random(entry);
	if (entry.Kind == SYNC_RANDOM_CRITICAL) {
		Note_Outside_Logic("scenario random draw", entry.Caller);
	}
}


uint32_t Sync_Take_Draw_Digest(unsigned & count)
{
	uint32_t const digest = Scenario_Draw_Digest;
	count = Scenario_Draw_Count;
	Scenario_Draw_Digest = FNV_BASIS;
	Scenario_Draw_Count = 0;
	return(digest);
}


void Sync_Record_Facing_Impl(DirType const & facing, uintptr_t caller)
{
	SyncFacingEntryType entry {};
	entry.Frame = Frame;
	entry.Caller = Sync_Caller_RVA(caller);
	entry.Facing = (int16_t)(int)facing.As_Dir256();
	entry.Kind = SYNC_FACING_SET;
	SyncRecorder.Add_Facing(entry);
	Note_Outside_Logic("facing", entry.Caller);
}


static SyncTargetEntryType Target_Entry(AbstractClass const & subject, AbstractClass const * target, uintptr_t caller)
{
	SyncTargetEntryType entry {};
	entry.Frame = Frame;
	entry.Caller = Sync_Caller_RVA(caller);
	entry.SubjectRTTI = (int8_t)subject.Fetch_RTTI();
	entry.SubjectID = subject.Fetch_ID();
	entry.TargetRTTI = (int8_t)(target != nullptr ? target->Fetch_RTTI() : RTTI_NONE);
	entry.TargetID = (target != nullptr ? target->Fetch_ID() : 0);
	return(entry);
}


void Sync_Record_Target_Impl(AbstractClass const & subject, AbstractClass const * target, uintptr_t caller)
{
	SyncTargetEntryType const entry = Target_Entry(subject, target, caller);
	SyncRecorder.Add_Target(entry);
	Note_Outside_Logic("target", entry.Caller);
}


void Sync_Record_Destination_Impl(AbstractClass const & subject, AbstractClass const * target, uintptr_t caller)
{
	SyncTargetEntryType const entry = Target_Entry(subject, target, caller);
	SyncRecorder.Add_Destination(entry);
	Note_Outside_Logic("destination", entry.Caller);
}


void Sync_Record_Mission_Impl(ObjectClass const & subject, int before, int after, int kind, uintptr_t caller)
{
	SyncMissionEntryType entry {};
	entry.Frame = Frame;
	entry.Caller = Sync_Caller_RVA(caller);
	entry.SubjectRTTI = (int8_t)subject.Fetch_RTTI();
	entry.SubjectID = subject.Fetch_ID();
	entry.Before = (int8_t)before;
	entry.After = (int8_t)after;
	entry.Kind = (uint8_t)kind;
	SyncRecorder.Add_Mission(entry);
	Note_Outside_Logic("mission", entry.Caller);
}


void Sync_Record_Anim_Impl(AnimClass const & anim, Coord const & coord, uintptr_t caller)
{
	SyncAnimEntryType entry {};
	entry.Frame = Frame;
	entry.Caller = Sync_Caller_RVA(caller);
	entry.AnimID = anim.Fetch_ID();
	entry.TypeHeapID = (int16_t)(anim.Class != nullptr ? anim.Class->Fetch_Heap_ID() : -1);
	entry.X = coord.X;
	entry.Y = coord.Y;
	entry.Z = coord.Z;
	SyncRecorder.Add_Anim(entry);
	Note_Outside_Logic("animation", entry.Caller);
}


void Sync_Record_Event_Impl(EventClass const & event, int source)
{
	switch (event.Type) {
		case EventClass::FRAMEINFO:
		case EventClass::FRAMESYNC:
		case EventClass::RESPONSE_TIME:
		case EventClass::PROCESS_TIME:
		case EventClass::TIMING:
			return;
		default:
			break;
	}

	SyncEventEntryType entry {};
	entry.Frame = event.Frame;
	entry.SeenAt = Frame;
	entry.House = event.ID;
	entry.Type = event.Type;
	entry.Source = (uint8_t)source;

	entry.Length = (uint8_t)event.Sync_Record_Bytes(entry.Bytes, sizeof(entry.Bytes));

	if (source == SYNC_EVENT_QUEUED) {
		SyncRecorder.Add_Queued_Event(entry);
	} else {
		SyncRecorder.Add_Executed_Event(entry);
	}
}


void Sync_Recorder_Arm(void)
{
	SyncRecorder.Reset();

	bool const network = (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET);
	SyncRecorder.Set_Recording(network || Session.Record || Session.Play);

	ModuleBase = (uintptr_t)GetModuleHandle(nullptr);
	ModuleSize = 0;
	MapImageBase = 0;
	if (ModuleBase != 0) {
		IMAGE_DOS_HEADER const * dos = (IMAGE_DOS_HEADER const *)ModuleBase;
		if (dos->e_magic == IMAGE_DOS_SIGNATURE) {
			IMAGE_NT_HEADERS const * nt = (IMAGE_NT_HEADERS const *)(ModuleBase + dos->e_lfanew);
			if (nt->Signature == IMAGE_NT_SIGNATURE) {
				ModuleSize = nt->OptionalHeader.SizeOfImage;
			}
		}
	}

	MapImageBase = Sync_Preferred_Image_Base();

	SyncCallerContextType context;
	context.MapImageBase = MapImageBase;
	context.Describe = Sync_Describe_Caller;
	Sync_Set_Caller_Context(context);
}


void Sync_Recorder_Disarm(void)
{
	SyncRecorder.Set_Recording(false);
	SyncRecorder.Reset();
}


static char const * Anim_Name(int heap_id)
{
	if (heap_id >= 0 && heap_id < AnimTypes.Count()) {
		return(AnimTypes[heap_id]->Name());
	}
	return("?");
}


static char const * Mission_Name(int mission)
{
	return(MissionClass::Mission_Name((MissionType)mission));
}


static char const * Rtti_Name(int rtti)
{
	return(Name_From_RTTI((RTTIType)rtti));
}


static char const * Event_Name(int type)
{
	if (type >= 0 && type < EventClass::LAST_EVENT) {
		return(EventClass::EventNames[type]);
	}
	return("?");
}


SyncNamesType const & Sync_Engine_Names(void)
{
	static SyncNamesType const names = { Rtti_Name, Mission_Name, Event_Name, Anim_Name };
	return(names);
}

/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ui/screens/cncnetlobby/uicncnetmatch.h"

#include "_ui.h"
#include "cncnet/cncnettunnelchoice.h"
#include "cncnet/cncnettunnellist.h"
#include "dbgprint.h"
#include "gamedirs.h"
#include "globals.h"
#include "misc.h"
#include "mods.h"
#include "monotonic.h"
#include "sdl/sdlwindow.h"
#include "shellmap.h"
#include "strutil.h"
#include "theme.h"
#include "ui/screens/cncnetlobby/uicncnetroom.h"
#include "version.h"
#include "win.h"

#include <optional>
#include <vector>


bool CnCNetRelayCheckClass::Can_Check(UICnCNetRoomSetupType const & setup, std::string const & host, uint16_t port)
{
	return(CnCNet_Is_Local_Relay(setup.Tunnel, host, port) || setup.Choice == nullptr || setup.Choice->List().Ready);
}


std::string CnCNetRelayCheckClass::Refusal(UICnCNetRoomSetupType const & setup, std::string const & host, uint16_t port, std::string const & subject)
{
	Verified.clear();
	if (CnCNet_Is_Local_Relay(setup.Tunnel, host, port)) {
		Verified = host;
		return(std::string());
	}
	CnCNetTunnelListType const list = setup.Choice != nullptr ? setup.Choice->List() : CnCNetTunnelListType();
	if (setup.Choice != nullptr && !list.Ready) {
		return("The CnCNet tunnel list is still loading");
	}

	auto const begin = std::chrono::steady_clock::now();
	bool const may_look_up = begin >= NextLookup;
	bool looked_up = false;
	CnCNetTunnelCheckType const check = CnCNet_Check_Tunnel(list.Tunnels, host, port,
		[&](std::string const & name) -> std::optional<uint32_t> {
			auto const spent = Monotonic_Elapsed_Milliseconds(begin);
			if (!may_look_up || spent >= 3000) {
				return(std::nullopt);
			}
			looked_up = true;
			return(CnCNet_Resolve_IPv4(name, static_cast<int>(3000 - spent)));
		});
	if (looked_up) {
		NextLookup = std::chrono::steady_clock::now() + std::chrono::seconds(15);
	}

	switch (check.Result) {
		case CnCNetTunnelListing::LISTED:
			Verified = check.Address;
			return(std::string());
		case CnCNetTunnelListing::NO_LIST:
			return("The CnCNet tunnel list could not be loaded");
		case CnCNetTunnelListing::UNRESOLVED:
			return(subject + " name " + host.substr(0, 60) + " could not be looked up");
		default:
			break;
	}
	return(subject + " " + host.substr(0, 60) + ":" + std::to_string(port) + " is not on the CnCNet tunnel list");
}


#if defined(_WIN32)
namespace {

std::string Without_Separator(std::string path)
{
	while (!path.empty() && (path.back() == '\\' || path.back() == '/')) {
		path.pop_back();
	}
	return(path);
}


std::string Command_Line(std::string const & exe, std::string const & launch, std::string const & arguments)
{
	std::string command = "\"" + exe + "\" " + launch + " -MULTIINSTANCE";
	if (!Data_Directory().empty()) {
		command += " \"-DATADIR=" + Without_Separator(Data_Directory()) + "\"";
	}
	if (!User_Directory().empty()) {
		command += " \"-USERDIR=" + Without_Separator(User_Directory()) + "\"";
	}
	for (std::string const & mod : Command_Line_Mods()) {
		command += " \"-MOD=" + mod + "\"";
	}
	if (WindowedMode) {
		command += " -WIN";
	}
	if (!arguments.empty()) {
		command += " " + arguments;
	}
	return(command);
}

}


CnCNetGameCopyType CnCNet_Run_Game_Copy(std::string const & launch, std::string const & arguments, std::function<bool(void)> const & serve)
{
	CnCNetGameCopyType copy;
	bool truncated = false;
	std::string const exe = Executable_Path(&truncated);
	if (exe.empty() || truncated) {
		copy.Code = ERROR_BAD_PATHNAME;
		return(copy);
	}
	std::string const command = Command_Line(exe, launch, arguments);
	std::vector<char> line(command.begin(), command.end());
	line.push_back('\0');

	STARTUPINFOA startup{};
	startup.cb = sizeof(startup);
	PROCESS_INFORMATION process{};
	if (!CreateProcessA(exe.c_str(), line.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &process)) {
		copy.Code = GetLastError();
		return(copy);
	}
	CloseHandle(process.hThread);
	copy.Started = true;

	// Until the copy ends, the lobby hides its window and pauses its menu battle and music, so the copy gets the processor.
	uint64_t const frames_at_start = Shellmap_Frame_Count();
	Shellmap_Pause();
	Theme.Pause();
	Main_Window_Set_Shown(false);
	bool is_ended = false;
	for (;;) {
		// Wakes for a window message or after 150 ms. Returns when the copy has ended or the wait fails.
		DWORD const wait = MsgWaitForMultipleObjects(1, &process.hProcess, FALSE, 150, QS_ALLINPUT);
		if (wait != WAIT_OBJECT_0 + 1 && wait != WAIT_TIMEOUT) {
			break;
		}
		Main_Window_Pump_Events();
		if (!serve() && !is_ended) {
			is_ended = true;
			TerminateProcess(process.hProcess, 1);
		}
	}
	GetExitCodeProcess(process.hProcess, &copy.Code);
	CloseHandle(process.hProcess);
	Main_Window_Set_Shown(true);
	Theme.Resume();
	Shellmap_Resume();
	DebugString("[CnCNet] The copy of the game ended with code %lu. Menu battle frames: %llu at its start, %llu at its end.\n", copy.Code,
		static_cast<unsigned long long>(frames_at_start), static_cast<unsigned long long>(Shellmap_Frame_Count()));
	return(copy);
}
#else
CnCNetGameCopyType CnCNet_Run_Game_Copy(std::string const &, std::string const &, std::function<bool(void)> const &)
{
	return(CnCNetGameCopyType());
}
#endif

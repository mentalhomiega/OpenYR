/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <string>
#include <vector>

/*
 * Sending the install log to the report server the game uses, with the player's click as consent. The zip and the note
 * are the game's own report format (code/report/reportupload), with the kind "install".
 */
namespace launcher {

struct InstallReportType
{
	std::string Zip;
	std::string Meta;

	// What the player is shown before anything is sent: the files and their sizes, and the text of the newest log.
	std::wstring Summary;
	std::wstring Preview;
};

// Packs the newest install logs of the install folder (<folder>\Logs\install-*.log, at most three). False with the reason
// when there is no log.
bool Build_Install_Report(std::wstring const & folder, std::wstring const & build, InstallReportType & report, std::wstring & error);

// POSTs the report to the report servers in turn, as the game does, and says in words how it went. True when one took it.
bool Send_Install_Report(InstallReportType const & report, std::vector<std::string> const & addresses, std::wstring & result);

// Shows what would be sent and asks; the report goes only when the player chooses Send report. A silent run sends nothing.
// `what` names what failed, for the first line. True when a report was sent.
bool Offer_Install_Report(std::wstring const & folder, std::wstring const & what);

}

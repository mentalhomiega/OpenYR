/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "launcher_report.h"

#include "launcher_core.h"
#include "launcher_system.h"
#include "report/reportupload.h"
#include "setup_core.h"

#include <windows.h>

#include <algorithm>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace fs = std::filesystem;

namespace launcher {
namespace {

constexpr std::size_t MaxLogs = 3;
constexpr std::size_t PreviewLines = 14;


std::string Utc_Stamp(char const * format)
{
	std::time_t const now = std::time(nullptr);
	std::tm utc{};
	gmtime_s(&utc, &now);
	char text[40] = {};
	std::strftime(text, sizeof(text), format, &utc);
	return(text);
}


// The last lines of a text, so a long log shows its end, where the failure is.
std::string Tail_Lines(std::string const & text, std::size_t count)
{
	std::size_t at = text.size();
	for (std::size_t seen = 0; at > 0 && seen <= count; at--) {
		if (text[at - 1] == '\n' && ++seen > count) {
			break;
		}
	}
	return(text.substr(at));
}

}


bool Build_Install_Report(std::wstring const & folder, std::wstring const & build, InstallReportType & report, std::wstring & error)
{
	report = InstallReportType();
	fs::path const logs = fs::path(folder) / L"Logs";
	std::vector<fs::path> found;
	std::error_code walk;
	for (fs::directory_iterator it(logs, walk), end; !walk && it != end; it.increment(walk)) {
		std::wstring const name = it->path().filename().wstring();
		if (name.rfind(L"install-", 0) == 0 && it->path().extension() == L".log") {
			found.push_back(it->path());
		}
	}
	if (found.empty()) {
		error = L"There is no install log in " + logs.wstring() + L".";
		return(false);
	}
	std::sort(found.begin(), found.end(), std::greater<fs::path>());	// install-<date>.log: newest date first
	found.resize(std::min(found.size(), MaxLogs));

	std::vector<ReportFileType> files;
	for (fs::path const & path : found) {
		ReportFileType file;
		if (Report_File_Entry(path, file)) {
			files.push_back(file);
		}
	}
	std::vector<ReportFileType> kept;
	std::vector<ReportFileType> left_out;
	std::string zip_error;
	if (!Report_Build_Zip(files, REPORT_MAX_BYTES, kept, left_out, report.Zip, zip_error) || kept.empty()) {
		error = L"The install log could not be packed. " + Utf8_To_Wide(zip_error);
		return(false);
	}

	std::string const id = Utc_Stamp("%Y%m%d-%H%M%S") + "-install-" + std::to_string(GetCurrentProcessId()) + "-" + std::to_string(GetTickCount64() % 1000);
	report.Meta = Report_Meta_Json(Wide_To_Utf8(build.empty() ? std::wstring(L"unknown") : build), ReportKind::Install, Utc_Stamp("%Y-%m-%dT%H:%M:%SZ"), id, std::string());
	report.Summary = Utf8_To_Wide(Report_File_List_Text(kept, left_out, report.Zip.size()));

	std::ifstream newest(kept.front().Path, std::ios::binary);
	std::string const text((std::istreambuf_iterator<char>(newest)), std::istreambuf_iterator<char>());
	report.Preview = Utf8_To_Wide(Tail_Lines(text, PreviewLines));
	return(true);
}


bool Send_Install_Report(InstallReportType const & report, std::vector<std::string> const & addresses, std::wstring & result)
{
	unsigned status = 0;
	std::wstring error;
	std::wstring const header = L"X-OpenYR-Report: " + Utf8_To_Wide(report.Meta) + L"\r\n";
	ReportSendResult const sent = Report_Send_In_Turn(addresses, [&](std::string const & address) {
		ReportAnswerType answer;
		error.clear();
		Http_Post(Utf8_To_Wide(address), report.Zip, L"application/zip", header, 30 * 1000, status, answer.Text, error);
		answer.Status = static_cast<int>(status);
		return(answer);
	});
	switch (sent) {
		case ReportSendResult::Sent:
			result = L"The report was sent. Thank you.";
			return(true);
		case ReportSendResult::Refused:
			result = L"The report server did not accept it (status " + std::to_wstring(status) + L").";
			return(false);
		default:
			result = L"The report could not be sent" + (error.empty() ? std::wstring(L" (status " + std::to_wstring(status) + L")") : L": " + error) + L" You can try again later from the launcher with /SENDLOG.";
			return(false);
	}
}


bool Offer_Install_Report(std::wstring const & folder, std::wstring const & what)
{
	InstallReportType report;
	std::wstring error;
	std::wstring const build = setup::Read_Installed(folder).Build;
	if (!Build_Install_Report(folder, build, report, error)) {
		return(false);
	}

	std::vector<std::string> const addresses = Report_Addresses(std::string());
	std::wstring shown;
	for (std::string const & address : addresses) {
		shown += (shown.empty() ? L"" : L" or, if that fails, to ") + Utf8_To_Wide(address);
	}
	std::wstring const content = what + L"\n\nSend the install log to the OpenYR developers so they can fix it? "
		+ L"Nothing is sent unless you choose Send report. The report is a zip of the files below, with the OpenYR build; "
		+ L"it goes to " + shown + L".\n\nThe log has the folders involved (they can include your Windows user name) and the errors, nothing else.";
	std::wstring const detail = report.Summary + L"\n\nEnd of the newest log:\n" + report.Preview;
	if (!Ask_Send(L"The install did not finish", content, detail, L"Send report", L"Don't send")) {
		return(false);
	}

	std::wstring result;
	bool const sent = Send_Install_Report(report, addresses, result);
	Show_Message(result, !sent);
	return(sent);
}

}

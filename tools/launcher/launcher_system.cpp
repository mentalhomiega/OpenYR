/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "launcher_system.h"

#include "launcher_core.h"
#include "setup_names.h"

#include <bcrypt.h>
#include <commctrl.h>
#include <tlhelp32.h>
#include <winhttp.h>

#include <algorithm>
#include <atomic>
#include <cwchar>
#include <mutex>
#include <thread>
#include <vector>

namespace launcher {
namespace {

wchar_t const * const AppTitle = L"OpenYR";
wchar_t const * const ProgressClass = L"OpenYRLauncherProgress";
std::uint64_t const FeedLimit = 1024 * 1024;
// The most a single download may take in all. A slow connection is not cut off by this: a stalled one is, by the receive timeout.
DWORD const TotalCapMs = 3 * 60 * 60 * 1000;
DWORD const FeedDeadlineMs = 20 * 1000;

// WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 and _TLS1_3, which older headers do not define.
DWORD const SecureProtocolTls12 = 0x00000800;
DWORD const SecureProtocolTls13 = 0x00002000;
std::function<void(std::wstring const &)> & Network_Log_Sink(void)
{
	static std::function<void(std::wstring const &)> sink;
	return sink;
}


void Network_Log(std::wstring const & line)
{
	if (Network_Log_Sink()) {
		Network_Log_Sink()(line);
	}
}


struct TimeoutsType
{
	DWORD Resolve;
	DWORD Connect;
	DWORD Send;
	DWORD Receive;
};

// The feed starts the game within seconds on a dead network. A download waits longer for each step: the
// receive time is the longest the server may stay silent, not a limit on the whole file.
TimeoutsType const FeedTimeouts = {5000, 5000, 8000, 8000};
TimeoutsType const DownloadTimeouts = {10000, 15000, 30000, 60000};

// Which proxy settings a try uses. The tries alternate, so a wrong guess on one is not repeated.
enum class ProxyModeType { Automatic, MachineDefault };

// WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, which headers for older Windows lack.
DWORD const AccessTypeAutomaticProxy = 4;

ProxyModeType Proxy_Mode_For_Attempt(unsigned attempt)
{
	return attempt % 2 == 1 ? ProxyModeType::Automatic : ProxyModeType::MachineDefault;
}

wchar_t const * Proxy_Mode_Text(ProxyModeType mode)
{
	return mode == ProxyModeType::Automatic ? L"the system's proxy settings" : L"the machine's WinHTTP proxy settings";
}


// The WinHTTP handles of one request, closed together. Redirects replace the connection and the request.
struct RequestType
{
	HINTERNET Session = nullptr;
	HINTERNET Connection = nullptr;
	HINTERNET Request = nullptr;

	// The answer to the last request: its status, its Content-Range text and the length of its body (0 when none).
	DWORD Status = 0;
	std::wstring ContentRange;
	std::uint64_t ContentLength = 0;

	// Guards the hop's handles, which another thread may close to abort a blocked call (see Abort).
	std::mutex Guard;
	bool Aborted = false;

	RequestType(void) = default;
	RequestType(RequestType const &) = delete;
	RequestType & operator = (RequestType const &) = delete;

	~RequestType(void)
	{
		Close_Hop();
		if (Session != nullptr) {
			WinHttpCloseHandle(Session);
		}
	}

	// Closes the hop's handles from any thread. A call blocked on them fails at once, and no later hop opens.
	void Abort(void)
	{
		std::lock_guard<std::mutex> const lock(Guard);
		Aborted = true;
		Close_Handles();
	}

	// Stores a new handle of the hop; after an Abort the handle is closed instead and false is returned.
	bool Adopt(HINTERNET & slot, HINTERNET handle)
	{
		std::lock_guard<std::mutex> const lock(Guard);
		if (handle != nullptr && Aborted) {
			WinHttpCloseHandle(handle);
			handle = nullptr;
		}
		slot = handle;
		return handle != nullptr;
	}

	void Close_Hop(void)
	{
		std::lock_guard<std::mutex> const lock(Guard);
		Close_Handles();
	}

	void Close_Handles(void)
	{
		if (Request != nullptr) {
			WinHttpCloseHandle(Request);
		}
		if (Connection != nullptr) {
			WinHttpCloseHandle(Connection);
		}
		Request = Connection = nullptr;
	}
};


// A session that uses the player's proxy: a manual proxy from the user's settings, else WinHTTP's automatic
// detection (WPAD and a configuration script). The machine default is the other mode.
HINTERNET Open_Session(ProxyModeType mode, TimeoutsType const & timeouts)
{
	wchar_t const * const agent = L"OpenYR-Launcher/1.0 (+https://github.com/mentalhomiega/OpenYR)";
	HINTERNET session = nullptr;

	if (mode == ProxyModeType::Automatic) {
		WINHTTP_CURRENT_USER_IE_PROXY_CONFIG config{};
		if (WinHttpGetIEProxyConfigForCurrentUser(&config)) {
			if (config.lpszProxy != nullptr && !config.fAutoDetect && config.lpszAutoConfigUrl == nullptr) {
				session = WinHttpOpen(agent, WINHTTP_ACCESS_TYPE_NAMED_PROXY, config.lpszProxy, config.lpszProxyBypass != nullptr ? config.lpszProxyBypass : WINHTTP_NO_PROXY_BYPASS, 0);
			}
			if (config.lpszProxy != nullptr) {
				GlobalFree(config.lpszProxy);
			}
			if (config.lpszProxyBypass != nullptr) {
				GlobalFree(config.lpszProxyBypass);
			}
			if (config.lpszAutoConfigUrl != nullptr) {
				GlobalFree(config.lpszAutoConfigUrl);
			}
		}
		if (session == nullptr) {
			session = WinHttpOpen(agent, AccessTypeAutomaticProxy, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
		}
	}
	if (session == nullptr) {
		session = WinHttpOpen(agent, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
	}
	if (session == nullptr) {
		return nullptr;
	}

	WinHttpSetTimeouts(session, timeouts.Resolve, timeouts.Connect, timeouts.Send, timeouts.Receive);

	// Offer TLS 1.2 and 1.3 only. A system that does not know 1.3 refuses the pair, and then gets 1.2 alone.
	DWORD protocols = SecureProtocolTls12 | SecureProtocolTls13;
	if (!WinHttpSetOption(session, WINHTTP_OPTION_SECURE_PROTOCOLS, &protocols, sizeof(protocols))) {
		protocols = SecureProtocolTls12;
		WinHttpSetOption(session, WINHTTP_OPTION_SECURE_PROTOCOLS, &protocols, sizeof(protocols));
	}

#ifdef WINHTTP_OPTION_IPV6_FAST_FALLBACK
	// A host whose IPv6 address does not answer falls back to IPv4 at once, not after the connect timeout.
	DWORD fallback = 1;
	WinHttpSetOption(session, WINHTTP_OPTION_IPV6_FAST_FALLBACK, &fallback, sizeof(fallback));
#endif
	return session;
}


std::wstring Query_Header_Text(HINTERNET request, DWORD query, wchar_t const * name = WINHTTP_HEADER_NAME_BY_INDEX)
{
	wchar_t text[2048] = {};
	DWORD size = sizeof(text) - sizeof(wchar_t);
	if (!WinHttpQueryHeaders(request, query, name, text, &size, WINHTTP_NO_HEADER_INDEX)) {
		return std::wstring();
	}
	return text;
}


/*
 * Opens a GET request for an https URL and reads the answer's header. Redirects are followed here, one
 * at a time, not by WinHTTP: GitHub sends a release download to another host, and when that host fails
 * the failure has to name it, not github.com. Each hop is written to the network log. Status 200 is
 * accepted, and 206 or 416 when a range was asked for (the caller reads RequestType::Status). Any other
 * status, and every WinHTTP error, fills `failure`.
 */
bool Open_Request(std::wstring const & first_url, TimeoutsType const & timeouts, ProxyModeType mode, std::wstring const & accept, std::uint64_t range_from, RequestType & result, NetFailureType & failure)
{
	failure.Item = launcher::Url_File_Name(first_url);
	result.Session = Open_Session(mode, timeouts);
	if (result.Session == nullptr) {
		failure.Step = NetStepType::Connect;
		failure.Code = GetLastError();
		return false;
	}

	std::wstring url = first_url;
	for (unsigned hop = 0; hop < 6; hop++) {
		URL_COMPONENTS parts{};
		parts.dwStructSize = sizeof(parts);
		wchar_t host[256] = {};
		wchar_t path[2048] = {};
		wchar_t extra[2048] = {};
		parts.lpszHostName = host;
		parts.dwHostNameLength = 256;
		parts.lpszUrlPath = path;
		parts.dwUrlPathLength = 2048;
		parts.lpszExtraInfo = extra;
		parts.dwExtraInfoLength = 2048;
		if (!WinHttpCrackUrl(url.c_str(), 0, 0, &parts)) {
			failure.Step = hop == 0 ? NetStepType::Connect : NetStepType::Redirect;
			failure.Code = ERROR_WINHTTP_INVALID_URL;
			return false;
		}
		failure.Host = host;

		result.Close_Hop();
		if (!result.Adopt(result.Connection, WinHttpConnect(result.Session, host, parts.nPort, 0))) {
			failure.Step = NetStepType::Connect;
			failure.Code = GetLastError();
			return false;
		}

		DWORD const flags = parts.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0;
		std::wstring const target = std::wstring(path) + extra;
		if (!result.Adopt(result.Request, WinHttpOpenRequest(result.Connection, L"GET", target.c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, flags))) {
			failure.Step = NetStepType::Connect;
			failure.Code = GetLastError();
			return false;
		}

		DWORD disable = WINHTTP_DISABLE_REDIRECTS;
		WinHttpSetOption(result.Request, WINHTTP_OPTION_DISABLE_FEATURE, &disable, sizeof(disable));

		std::wstring headers = L"Accept: " + accept + L"\r\n";
		if (range_from != 0) {
			headers += L"Range: bytes=" + std::to_wstring(range_from) + L"-\r\n";
		}
		if (!WinHttpSendRequest(result.Request, headers.c_str(), static_cast<DWORD>(headers.size()), WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) {
			failure.Step = NetStepType::Connect;
			failure.Code = GetLastError();
			return false;
		}
		if (!WinHttpReceiveResponse(result.Request, nullptr)) {
			failure.Step = NetStepType::Answer;
			failure.Code = GetLastError();
			return false;
		}

		DWORD status = 0;
		DWORD size = sizeof(status);
		if (!WinHttpQueryHeaders(result.Request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX)) {
			failure.Step = NetStepType::Answer;
			failure.Code = GetLastError();
			return false;
		}
		result.Status = status;

		if (Is_Redirect_Status(status)) {
			std::wstring const next = Resolve_Redirect(url, Query_Header_Text(result.Request, WINHTTP_QUERY_LOCATION));
			failure.Step = NetStepType::Redirect;
			if (next.empty()) {
				failure.Code = ERROR_WINHTTP_REDIRECT_FAILED;
				Network_Log(L"Redirect " + std::to_wstring(status) + L" from " + failure.Host + L" has no usable https address.");
				return false;
			}
			Network_Log(L"Redirect " + std::to_wstring(status) + L" from " + failure.Host + L" to " + next.substr(0, next.find_first_of(L"?#")));
			url = next;
			continue;
		}

		bool const accepted = status == 200 || (range_from != 0 && (status == 206 || status == 416));
		if (!accepted) {
			failure.Step = NetStepType::Answer;
			failure.Status = status;
			return false;
		}

		result.ContentRange = Query_Header_Text(result.Request, WINHTTP_QUERY_CUSTOM, L"Content-Range");
		std::wstring const length = Query_Header_Text(result.Request, WINHTTP_QUERY_CONTENT_LENGTH);
		result.ContentLength = length.empty() ? 0 : _wcstoui64(length.c_str(), nullptr, 10);
		return true;
	}

	failure.Step = NetStepType::Redirect;
	failure.Code = ERROR_WINHTTP_REDIRECT_FAILED;
	return false;
}


bool Read_Local(std::wstring const & path, std::string & body, std::wstring & error)
{
	if (!Read_Bytes(path, body, FeedLimit)) {
		error = L"Could not read " + path + L".";
		return false;
	}
	return true;
}


void Pump_Pending(void)
{
	MSG message{};
	while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
		TranslateMessage(&message);
		DispatchMessageW(&message);
	}
}


LRESULT CALLBACK Progress_Procedure(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	// The window has no close button, but Alt+F4 must not destroy it while the update runs.
	if (message == WM_CLOSE) {
		return 0;
	}
	return DefWindowProcW(window, message, wparam, lparam);
}


std::wstring Hex_Encode(BYTE const * data, DWORD size)
{
	std::wstring text;
	for (DWORD index = 0; index < size; index++) {
		wchar_t pair[3] = {};
		swprintf(pair, 3, L"%02x", static_cast<unsigned>(data[index]));
		text += pair;
	}
	return text;
}

}


bool Read_Bytes(std::wstring const & path, std::string & bytes, std::uint64_t limit)
{
	bytes.clear();

	HANDLE const file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (file == INVALID_HANDLE_VALUE) {
		return false;
	}

	LARGE_INTEGER size{};
	bool ok = GetFileSizeEx(file, &size) && size.QuadPart >= 0 && static_cast<std::uint64_t>(size.QuadPart) <= limit;
	if (ok) {
		bytes.assign(static_cast<std::size_t>(size.QuadPart), '\0');
		std::size_t done = 0;
		while (ok && done < bytes.size()) {
			DWORD const want = static_cast<DWORD>(std::min<std::size_t>(bytes.size() - done, 1u << 20));
			DWORD got = 0;
			ok = ReadFile(file, bytes.data() + done, want, &got, nullptr) && got > 0;
			done += got;
		}
	}

	CloseHandle(file);
	return ok;
}


void Set_Network_Log(std::function<void(std::wstring const &)> const & sink)
{
	Network_Log_Sink() = sink;
}


namespace {

// How one try ended. Network failures may be retried (see Is_Retryable_Failure); the others end the download.
enum class AttemptType { Done, Network, Stopped, Corrupt };


// One try at the feed text.
AttemptType Fetch_Once(std::wstring const & source, ProxyModeType mode, std::string & body, NetFailureType & failure, std::wstring & error)
{
	body.clear();

	RequestType request;
	if (!Open_Request(source, FeedTimeouts, mode, L"application/vnd.github+json", 0, request, failure)) {
		return AttemptType::Network;
	}

	// The timeouts apply to each step, so a feed that trickles in is cut off by a total time.
	ULONGLONG const deadline = GetTickCount64() + FeedDeadlineMs;
	for (;;) {
		if (GetTickCount64() >= deadline) {
			error = L"The feed took too long to download.";
			return AttemptType::Stopped;
		}

		DWORD available = 0;
		if (!WinHttpQueryDataAvailable(request.Request, &available)) {
			failure.Step = NetStepType::Read;
			failure.Code = GetLastError();
			return AttemptType::Network;
		}
		if (available == 0) {
			return AttemptType::Done;
		}

		std::vector<char> chunk(available);
		DWORD read = 0;
		if (!WinHttpReadData(request.Request, chunk.data(), available, &read) || read == 0) {
			failure.Step = NetStepType::Read;
			failure.Code = GetLastError();
			return AttemptType::Network;
		}
		body.append(chunk.data(), read);
		if (body.size() > FeedLimit) {
			error = L"The feed is larger than the limit.";
			return AttemptType::Stopped;
		}
	}
}


// Waits before a retry in short steps, so a cancel and the window's messages are not held up. False when cancelled.
bool Wait_To_Retry(DWORD delay_ms, std::function<bool()> const & cancelled, ProgressType const & progress, std::uint64_t done, std::uint64_t total)
{
	for (DWORD waited = 0; waited < delay_ms; waited += 200) {
		if (cancelled && cancelled()) {
			return false;
		}
		progress(done, total);
		Sleep(200);
	}
	return true;
}


std::uint64_t File_Size(std::wstring const & name)
{
	WIN32_FILE_ATTRIBUTE_DATA info{};
	if (!GetFileAttributesExW(name.c_str(), GetFileExInfoStandard, &info)) {
		return 0;
	}
	return (static_cast<std::uint64_t>(info.nFileSizeHigh) << 32) | info.nFileSizeLow;
}


// Aborts a request when the caller's cancel test turns true, so a call blocked in WinHTTP (a slow answer, a stalled
// body) ends at once instead of after its timeout. Stops watching when destroyed.
class CancelWatchType
{
	public:
		CancelWatchType(RequestType & request, std::function<bool()> const & cancelled)
		{
			if (!cancelled) {
				return;
			}
			Thread = std::thread([this, &request, cancelled]() {
				while (!Stop) {
					if (cancelled()) {
						request.Abort();
						return;
					}
					Sleep(50);
				}
			});
		}

		~CancelWatchType()
		{
			Stop = true;
			if (Thread.joinable()) {
				Thread.join();
			}
		}

		CancelWatchType(CancelWatchType const &) = delete;
		CancelWatchType & operator = (CancelWatchType const &) = delete;

	private:
		std::atomic<bool> Stop{false};
		std::thread Thread;
};


// One try at a download. With Resume set, a partial file at the path is continued by a range request.
AttemptType Download_Once(std::wstring const & source, std::wstring const & path, DownloadOptionsType const & options, ProgressType const & progress, ProxyModeType mode, NetFailureType & failure, std::wstring & error)
{
	auto const cancelled = [&options]() { return options.Cancelled && options.Cancelled(); };
	std::wstring const too_big = L"The download is larger than the server said or than the limit for this file.";

	// A partial file is continued only when the caller asked for it.
	std::uint64_t have = options.Resume ? File_Size(path) : 0;
	if (!options.Resume) {
		DeleteFileW(path.c_str());
	}

	RequestType request;
	CancelWatchType const watch(request, Source_Kind(source) == SourceType::LocalFile ? std::function<bool()>() : options.Cancelled);
	HANDLE input = INVALID_HANDLE_VALUE;
	std::uint64_t total = 0;

	if (Source_Kind(source) == SourceType::LocalFile) {
		input = CreateFileW(source.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		LARGE_INTEGER length{};
		if (input == INVALID_HANDLE_VALUE || !GetFileSizeEx(input, &length)) {
			error = L"Could not read " + source + L".";
			if (input != INVALID_HANDLE_VALUE) {
				CloseHandle(input);
			}
			return AttemptType::Stopped;
		}
		total = static_cast<std::uint64_t>(length.QuadPart);
		if (have > total) {
			have = 0;
		}
		LARGE_INTEGER at{};
		at.QuadPart = static_cast<LONGLONG>(have);
		SetFilePointerEx(input, at, nullptr, FILE_BEGIN);
	} else {
		if (!Open_Request(source, DownloadTimeouts, mode, L"*/*", have, request, failure)) {
			if (cancelled()) {
				error = L"Cancelled.";
				return AttemptType::Stopped;
			}
			return AttemptType::Network;
		}

		ResumeDecisionType const decision = Plan_Resume(have, request.Status, request.ContentRange, request.ContentLength);
		failure.Step = NetStepType::Answer;
		if (decision.Action == ResumeActionType::Complete) {
			Network_Log(L"The partial file is already the whole file (" + std::to_wstring(have) + L" bytes).");
			progress(have, have);
			return AttemptType::Done;
		}
		if (decision.Action == ResumeActionType::Discard) {
			Network_Log(L"The server's answer (status " + std::to_wstring(request.Status) + L", range \"" + request.ContentRange + L"\") does not fit the " + std::to_wstring(have) + L" bytes on disk. Starting the file again.");
			DeleteFileW(path.c_str());
			return AttemptType::Network;
		}
		if (decision.Action == ResumeActionType::Restart) {
			have = 0;
		}
		total = decision.Total;
	}

	std::uint64_t const limit = options.Limit == 0 ? DownloadLimit : options.Limit;
	if (total > limit) {
		error = L"The download is larger than the limit for this file.";
		if (input != INVALID_HANDLE_VALUE) {
			CloseHandle(input);
		}
		return AttemptType::Corrupt;
	}

	HANDLE const file = CreateFileW(path.c_str(), have != 0 ? FILE_APPEND_DATA : GENERIC_WRITE, 0, nullptr, have != 0 ? OPEN_EXISTING : CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (file == INVALID_HANDLE_VALUE) {
		error = L"Could not write " + path + L" (error " + std::to_wstring(GetLastError()) + L").";
		if (input != INVALID_HANDLE_VALUE) {
			CloseHandle(input);
		}
		return AttemptType::Stopped;
	}

	AttemptType result = AttemptType::Done;
	std::uint64_t done = have;
	std::vector<char> buffer(64 * 1024);
	ULONGLONG const deadline = GetTickCount64() + (options.TotalMs == 0 ? TotalCapMs : options.TotalMs);
	for (;;) {
		if (cancelled()) {
			error = L"Cancelled.";
			result = AttemptType::Stopped;
			break;
		}
		if (GetTickCount64() >= deadline) {
			error = L"The download took too long.";
			result = AttemptType::Stopped;
			break;
		}

		DWORD read = 0;
		if (input != INVALID_HANDLE_VALUE) {
			if (!ReadFile(input, buffer.data(), static_cast<DWORD>(buffer.size()), &read, nullptr)) {
				error = L"Could not read " + source + L".";
				result = AttemptType::Stopped;
				break;
			}
		} else {
			DWORD available = 0;
			failure.Step = NetStepType::Read;
			if (!WinHttpQueryDataAvailable(request.Request, &available)) {
				failure.Code = GetLastError();
				result = AttemptType::Network;
				break;
			}
			if (available > buffer.size()) {
				buffer.resize(available);
			}
			if (available != 0 && !WinHttpReadData(request.Request, buffer.data(), available, &read)) {
				failure.Code = GetLastError();
				result = AttemptType::Network;
				break;
			}
		}
		if (read == 0) {
			break;
		}

		DWORD wrote = 0;
		if (!WriteFile(file, buffer.data(), read, &wrote, nullptr) || wrote != read) {
			error = L"Could not write " + path + L" (error " + std::to_wstring(GetLastError()) + L").";
			result = AttemptType::Stopped;
			break;
		}
		done += read;
		if (done > limit || (total != 0 && done > total)) {
			error = too_big;
			result = AttemptType::Corrupt;
			break;
		}
		progress(done, total);
	}

	if (result == AttemptType::Network && cancelled()) {
		error = L"Cancelled.";
		result = AttemptType::Stopped;
	}

	bool const closed = CloseHandle(file) != 0;
	if (input != INVALID_HANDLE_VALUE) {
		CloseHandle(input);
	}
	if (result == AttemptType::Done && !closed) {
		error = L"Could not finish writing " + path + L".";
		return AttemptType::Stopped;
	}

	// The body ended before the length the server announced: the connection was cut. The part stays for the next try.
	if (result == AttemptType::Done && total != 0 && done != total) {
		failure.Step = NetStepType::Read;
		failure.Code = 0;
		Network_Log(L"The body ended at " + std::to_wstring(done) + L" of " + std::to_wstring(total) + L" bytes.");
		return AttemptType::Network;
	}
	return result;
}

}


bool Fetch_Text(std::wstring const & source, std::string & body, std::wstring & error, unsigned attempts)
{
	body.clear();

	switch (Source_Kind(source)) {
		case SourceType::LocalFile:
			return Read_Local(source, body, error);

		case SourceType::Refused:
			error = L"The feed address must start with https://, or be a full local path.";
			return false;

		case SourceType::Https:
			break;
	}

	for (unsigned attempt = 1; attempt <= attempts; attempt++) {
		NetFailureType failure;
		std::wstring problem;
		ProxyModeType const mode = Proxy_Mode_For_Attempt(attempt);
		AttemptType const result = Fetch_Once(source, mode, body, failure, problem);
		if (result == AttemptType::Done) {
			return true;
		}

		if (result == AttemptType::Network) {
			Network_Log(L"Feed try " + std::to_wstring(attempt) + L" of " + std::to_wstring(attempts) + L" (" + Proxy_Mode_Text(mode) + L") failed: " + Net_Failure_Detail(failure));
			error = Describe_Net_Failure(failure);
		} else {
			Network_Log(L"Feed try " + std::to_wstring(attempt) + L" failed: " + problem);
			error = problem;
		}
		if (result != AttemptType::Network || !Is_Retryable_Failure(failure) || attempt == attempts) {
			break;
		}
		Sleep(std::min<unsigned>(Retry_Delay_Ms(attempt + 1), 2000));
	}
	body.clear();
	return false;
}


bool Download_File(std::wstring const & source, std::wstring const & path, ProgressType const & progress, std::wstring & error)
{
	return Download_To_File(source, path, DownloadOptionsType(), progress, error);
}


bool Download_To_File(std::wstring const & source, std::wstring const & path, DownloadOptionsType const & options, ProgressType const & progress, std::wstring & error)
{
	error.clear();

	SourceType const kind = Source_Kind(source);
	if (kind == SourceType::Refused) {
		error = L"The download address must start with https://, or be a full local path.";
		return false;
	}

	unsigned const attempts = kind == SourceType::LocalFile ? 1 : MaxDownloadAttempts;
	std::wstring const name = Url_File_Name(source);
	DownloadOptionsType attempt_options = options;
	AttemptType result = AttemptType::Stopped;

	for (unsigned attempt = 1; attempt <= attempts; attempt++) {
		NetFailureType failure;
		std::wstring problem;
		ProxyModeType const mode = Proxy_Mode_For_Attempt(attempt);
		if (kind == SourceType::Https) {
			std::uint64_t const have = attempt_options.Resume ? File_Size(path) : 0;
			Network_Log(L"Download of " + name + L", try " + std::to_wstring(attempt) + L" of " + std::to_wstring(attempts) + L" using " + Proxy_Mode_Text(mode) + (have != 0 ? L", continuing at byte " + std::to_wstring(have) : std::wstring()));
		}

		result = Download_Once(source, path, attempt_options, progress, mode, failure, problem);
		if (result == AttemptType::Done) {
			return true;
		}

		if (result != AttemptType::Network) {
			error = problem;
			break;
		}

		Network_Log(L"Try " + std::to_wstring(attempt) + L" failed: " + Net_Failure_Detail(failure));
		error = Describe_Net_Failure(failure);
		if (attempt > 1) {
			error += L" Tried " + std::to_wstring(attempt) + L" times.";
		}
		if (!Is_Retryable_Failure(failure) || attempt == attempts) {
			break;
		}

		DWORD const delay = Retry_Delay_Ms(attempt + 1);
		Network_Log(L"Trying again in " + std::to_wstring(delay / 1000) + L" seconds" + (File_Size(path) != 0 && attempt_options.Resume ? L"." : L", continuing from the part already downloaded where the server allows."));
		attempt_options.Resume = true;
		if (!Wait_To_Retry(delay, options.Cancelled, progress, File_Size(path), 0)) {
			error = L"Cancelled.";
			result = AttemptType::Stopped;
			break;
		}
	}

	// A caller that did not ask to resume gets no part left behind. A file that is wrong stays out in any case.
	if (!options.Resume || result == AttemptType::Corrupt) {
		DeleteFileW(path.c_str());
	}
	if (error.empty()) {
		error = L"The download stopped before it was complete.";
	}
	return false;
}


bool Sha256_File(std::wstring const & path, std::string & digest, std::wstring & error, ContinueType const & keep_going)
{
	digest.clear();

	BCRYPT_ALG_HANDLE algorithm = nullptr;
	if (!BCRYPT_SUCCESS(BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0))) {
		error = L"SHA-256 is not available on this system.";
		return false;
	}

	DWORD object_size = 0;
	DWORD hash_size = 0;
	DWORD result_size = 0;
	bool ok = BCRYPT_SUCCESS(BCryptGetProperty(algorithm, BCRYPT_OBJECT_LENGTH, reinterpret_cast<PUCHAR>(&object_size), sizeof(object_size), &result_size, 0))
		&& BCRYPT_SUCCESS(BCryptGetProperty(algorithm, BCRYPT_HASH_LENGTH, reinterpret_cast<PUCHAR>(&hash_size), sizeof(hash_size), &result_size, 0));

	std::vector<UCHAR> object(ok ? object_size : 0);
	BCRYPT_HASH_HANDLE hash = nullptr;
	ok = ok && BCRYPT_SUCCESS(BCryptCreateHash(algorithm, &hash, object.data(), object_size, nullptr, 0, 0));

	HANDLE const file = ok ? CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr) : INVALID_HANDLE_VALUE;
	ok = ok && file != INVALID_HANDLE_VALUE;
	if (!ok) {
		error = L"Could not read " + path + L" to check it.";
	}

	LARGE_INTEGER file_size{};
	std::uint64_t hashed = 0;
	if (ok && keep_going && !GetFileSizeEx(file, &file_size)) {
		file_size.QuadPart = 0;
	}

	std::vector<UCHAR> buffer(1 << 20);
	while (ok) {
		if (keep_going && !keep_going(hashed, static_cast<std::uint64_t>(file_size.QuadPart))) {
			ok = false;
			break;
		}
		DWORD read = 0;
		if (!ReadFile(file, buffer.data(), static_cast<DWORD>(buffer.size()), &read, nullptr)) {
			ok = false;
			break;
		}
		if (read == 0) {
			break;
		}
		ok = BCRYPT_SUCCESS(BCryptHashData(hash, buffer.data(), read, 0));
		hashed += read;
	}

	std::vector<UCHAR> sum(ok ? hash_size : 0);
	ok = ok && BCRYPT_SUCCESS(BCryptFinishHash(hash, sum.data(), hash_size, 0));
	if (ok) {
		digest = Wide_To_Utf8(Hex_Encode(sum.data(), hash_size));
	}

	if (file != INVALID_HANDLE_VALUE) {
		CloseHandle(file);
	}
	if (hash != nullptr) {
		BCryptDestroyHash(hash);
	}
	BCryptCloseAlgorithmProvider(algorithm, 0);
	return ok;
}


std::wstring Game_Exe_Path(std::wstring const & folder)
{
	std::wstring const current = folder + L"\\" + setup::GameExeName;
	std::wstring const legacy = folder + L"\\" + setup::LegacyGameExeName;
	bool const has_current = GetFileAttributesW(current.c_str()) != INVALID_FILE_ATTRIBUTES;
	bool const has_legacy = GetFileAttributesW(legacy.c_str()) != INVALID_FILE_ATTRIBUTES;
	return !has_current && has_legacy ? legacy : current;
}


namespace {

// True when a process named exe_name runs from exactly this path.
bool Process_Running_From(wchar_t const * exe_name, std::wstring const & path_wanted)
{
	HANDLE const snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	if (snapshot == INVALID_HANDLE_VALUE) {
		return false;
	}

	bool running = false;
	PROCESSENTRY32W entry{};
	entry.dwSize = sizeof(entry);
	if (Process32FirstW(snapshot, &entry)) {
		do {
			if (_wcsicmp(entry.szExeFile, exe_name) != 0) {
				continue;
			}

			HANDLE const process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, entry.th32ProcessID);
			if (process == nullptr) {
				continue;
			}

			wchar_t path[MAX_PATH * 4] = {};
			DWORD size = MAX_PATH * 4;
			if (QueryFullProcessImageNameW(process, 0, path, &size) && _wcsicmp(path, path_wanted.c_str()) == 0) {
				running = true;
			}
			CloseHandle(process);
		} while (!running && Process32NextW(snapshot, &entry));
	}

	CloseHandle(snapshot);
	return running;
}

}


bool Game_Running(std::wstring const & folder)
{
	return Process_Running_From(setup::GameExeName, folder + L"\\" + setup::GameExeName)
		|| Process_Running_From(setup::LegacyGameExeName, folder + L"\\" + setup::LegacyGameExeName);
}


std::wstring Module_Path(void)
{
	wchar_t path[MAX_PATH * 4] = {};
	GetModuleFileNameW(nullptr, path, MAX_PATH * 4);
	return path;
}


std::wstring Folder_Of(std::wstring const & path)
{
	std::wstring::size_type slash = path.find_last_of(L'\\');
	return slash == std::wstring::npos ? std::wstring() : path.substr(0, slash);
}


bool Make_Update_Folder(std::wstring & folder, std::wstring & error)
{
	wchar_t temp[MAX_PATH] = {};
	DWORD const length = GetTempPathW(MAX_PATH, temp);
	if (length == 0 || length >= MAX_PATH) {
		error = L"There is no usable temporary folder.";
		return false;
	}

	std::wstring base = temp;
	if (!base.empty() && base.back() == L'\\') {
		base.pop_back();
	}

	// The name cannot be guessed, and the folder is closed to other users, because the update copy
	// runs from it and loads from it.
	std::wstring const random = Random_Hex(8);
	if (random.empty()) {
		error = L"The system could not make a random name for the update folder.";
		return false;
	}

	folder = base + L"\\OpenYR-Update-" + std::to_wstring(GetCurrentProcessId()) + L"-" + random;
	return Create_Private_Folder(folder, error);
}


bool Start_Process(std::wstring const & command_line, std::wstring const & folder, DWORD flags, PROCESS_INFORMATION & info, std::wstring & error)
{
	std::vector<wchar_t> buffer(command_line.begin(), command_line.end());
	buffer.push_back(L'\0');

	STARTUPINFOW startup{};
	startup.cb = sizeof(startup);
	info = PROCESS_INFORMATION{};
	if (!CreateProcessW(nullptr, buffer.data(), nullptr, nullptr, FALSE, flags, nullptr, folder.empty() ? nullptr : folder.c_str(), &startup, &info)) {
		error = L"Could not start a process (error " + std::to_wstring(GetLastError()) + L").";
		return false;
	}
	return true;
}


bool Wait_For_Process(HANDLE process, DWORD timeout_ms, DWORD & code)
{
	ULONGLONG const deadline = GetTickCount64() + timeout_ms;
	while (true) {
		DWORD const wait = MsgWaitForMultipleObjects(1, &process, FALSE, 100, QS_ALLINPUT);
		if (wait == WAIT_OBJECT_0) {
			return GetExitCodeProcess(process, &code) && code != STILL_ACTIVE;
		}

		Pump_Pending();
		if (GetTickCount64() >= deadline) {
			return false;
		}
	}
}


void Schedule_Folder_Removal(std::wstring const & folder)
{
	// Only an update folder in the temporary folder is removed. A path that cmd.exe would read
	// differently stays on disk.
	wchar_t temp[MAX_PATH] = {};
	DWORD const length = GetTempPathW(MAX_PATH, temp);
	if (length == 0 || length >= MAX_PATH || !Is_Update_Folder(folder, temp) || !Is_Safe_For_Cmd(folder)) {
		return;
	}

	wchar_t system[MAX_PATH] = {};
	GetSystemDirectoryW(system, MAX_PATH);

	// The delay lets this process exit first, so the folder's launcher copy is no longer in use.
	std::wstring const command = std::wstring(L"/d /v:off /s /c \"ping -n 3 127.0.0.1 >nul & rmdir /s /q \"") + folder + L"\"\"";
	std::wstring const line = std::wstring(system) + L"\\cmd.exe " + command;
	std::vector<wchar_t> buffer(line.begin(), line.end());
	buffer.push_back(L'\0');

	STARTUPINFOW startup{};
	startup.cb = sizeof(startup);
	PROCESS_INFORMATION process{};
	// CREATE_NO_WINDOW alone: with DETACHED_PROCESS the shell has no console at all, so Windows opens a visible one
	// for the ping it starts.
	if (CreateProcessW(nullptr, buffer.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process)) {
		CloseHandle(process.hThread);
		CloseHandle(process.hProcess);
	}
}


void Write_Stdout(std::wstring const & text)
{
	HANDLE const out = GetStdHandle(STD_OUTPUT_HANDLE);
	if (out == nullptr || out == INVALID_HANDLE_VALUE) {
		return;
	}

	std::string const bytes = Wide_To_Utf8(text + L"\r\n");
	DWORD written = 0;
	WriteFile(out, bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr);
}


namespace {

bool Silent_Run = false;

}


void Set_Silent(bool silent)
{
	Silent_Run = silent;
}


bool Ask_Update(std::wstring const & question)
{
	if (Silent_Run) {
		return false;
	}

	TASKDIALOG_BUTTON const buttons[] = {
		{IDYES, L"Yes"},
		{IDNO, L"Not now"},
	};

	TASKDIALOGCONFIG config{};
	config.cbSize = sizeof(config);
	config.dwFlags = TDF_ALLOW_DIALOG_CANCELLATION;
	config.dwCommonButtons = 0;
	config.pszWindowTitle = AppTitle;
	config.pszMainIcon = TD_INFORMATION_ICON;
	config.pszMainInstruction = question.c_str();
	config.pButtons = buttons;
	config.cButtons = 2;
	config.nDefaultButton = IDYES;

	int chosen = IDNO;
	if (FAILED(TaskDialogIndirect(&config, &chosen, nullptr, nullptr))) {
		// Without the dialog the answer is no; the launcher must not update unasked.
		return false;
	}
	return chosen == IDYES;
}


bool Http_Post(std::wstring const & url, std::string const & body, std::wstring const & content_type, std::wstring const & header, unsigned timeout_ms, unsigned & status, std::wstring & error)
{
	status = 0;
	URL_COMPONENTS parts{};
	parts.dwStructSize = sizeof(parts);
	wchar_t host[256] = {};
	wchar_t path[2048] = {};
	wchar_t extra[2048] = {};
	parts.lpszHostName = host;
	parts.dwHostNameLength = 256;
	parts.lpszUrlPath = path;
	parts.dwUrlPathLength = 2048;
	parts.lpszExtraInfo = extra;
	parts.dwExtraInfoLength = 2048;
	if (!WinHttpCrackUrl(url.c_str(), 0, 0, &parts) || parts.nScheme != INTERNET_SCHEME_HTTPS) {
		error = L"The report address is not a valid https:// address.";
		return false;
	}

	HINTERNET const session = WinHttpOpen(L"OpenYR-Launcher/1.0 (+https://github.com/mentalhomiega/OpenYR)", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
	if (session == nullptr) {
		error = L"Could not start the network connection.";
		return false;
	}
	WinHttpSetTimeouts(session, timeout_ms, timeout_ms, timeout_ms, timeout_ms);
	HINTERNET const connection = WinHttpConnect(session, host, parts.nPort, 0);
	std::wstring const target = std::wstring(path) + extra;
	HINTERNET const request = connection == nullptr ? nullptr : WinHttpOpenRequest(connection, L"POST", target.c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
	bool ok = request != nullptr;
	if (ok) {
		std::wstring const headers = L"Content-Type: " + content_type + L"\r\n" + header;
		ok = WinHttpSendRequest(request, headers.c_str(), static_cast<DWORD>(headers.size()), const_cast<char *>(body.data()), static_cast<DWORD>(body.size()), static_cast<DWORD>(body.size()), 0)
			&& WinHttpReceiveResponse(request, nullptr);
		if (ok) {
			DWORD code = 0;
			DWORD size = sizeof(code);
			if (WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &code, &size, WINHTTP_NO_HEADER_INDEX)) {
				status = code;
			}
		} else {
			NetFailureType failure;
			failure.Host = host;
			failure.Step = NetStepType::Answer;
			failure.Code = GetLastError();
			error = Describe_Net_Failure(failure);
		}
	} else {
		NetFailureType failure;
		failure.Host = host;
		failure.Code = GetLastError();
		error = Describe_Net_Failure(failure);
	}
	for (HINTERNET handle : {request, connection, session}) {
		if (handle != nullptr) {
			WinHttpCloseHandle(handle);
		}
	}
	return ok;
}


bool Ask_Send(std::wstring const & instruction, std::wstring const & content, std::wstring const & detail, std::wstring const & yes_label, std::wstring const & no_label)
{
	if (Silent_Run) {
		return false;
	}

	TASKDIALOG_BUTTON const buttons[] = {
		{IDYES, yes_label.c_str()},
		{IDNO, no_label.c_str()},
	};

	TASKDIALOGCONFIG config{};
	config.cbSize = sizeof(config);
	config.dwFlags = TDF_ALLOW_DIALOG_CANCELLATION | TDF_EXPAND_FOOTER_AREA | TDF_SIZE_TO_CONTENT;
	config.pszWindowTitle = AppTitle;
	config.pszMainIcon = TD_INFORMATION_ICON;
	config.pszMainInstruction = instruction.c_str();
	config.pszContent = content.c_str();
	config.pszExpandedInformation = detail.c_str();
	config.pszCollapsedControlText = L"Show what is sent";
	config.pszExpandedControlText = L"Hide what is sent";
	config.pButtons = buttons;
	config.cButtons = 2;
	config.nDefaultButton = IDNO;

	int chosen = IDNO;
	if (FAILED(TaskDialogIndirect(&config, &chosen, nullptr, nullptr))) {
		return false;
	}
	return chosen == IDYES;
}


void Show_Message(std::wstring const & text, bool is_error)
{
	if (Silent_Run) {
		return;
	}
	MessageBoxW(nullptr, text.c_str(), AppTitle, MB_OK | (is_error ? MB_ICONERROR : MB_ICONINFORMATION) | MB_TOPMOST);
}


ProgressWindowType::ProgressWindowType(void)
	: Window(nullptr), Line(nullptr), Bar(nullptr), Font(nullptr)
{
}


ProgressWindowType::~ProgressWindowType(void)
{
	Close();
}


bool ProgressWindowType::Create(std::wstring const & title)
{
	static bool registered = false;
	if (!registered) {
		WNDCLASSEXW cls{};
		cls.cbSize = sizeof(cls);
		cls.lpfnWndProc = Progress_Procedure;
		cls.hInstance = GetModuleHandleW(nullptr);
		cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
		cls.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
		cls.lpszClassName = ProgressClass;
		registered = RegisterClassExW(&cls) != 0;
		if (!registered) {
			return false;
		}
	}

	HDC const screen = GetDC(nullptr);
	int const dpi = GetDeviceCaps(screen, LOGPIXELSY);
	ReleaseDC(nullptr, screen);
	auto scale = [dpi](int value) { return MulDiv(value, dpi, 96); };

	RECT frame{0, 0, scale(440), scale(120)};
	AdjustWindowRectEx(&frame, WS_OVERLAPPED | WS_CAPTION, FALSE, 0);
	Window = CreateWindowExW(0, ProgressClass, title.c_str(), WS_OVERLAPPED | WS_CAPTION,
		CW_USEDEFAULT, CW_USEDEFAULT, frame.right - frame.left, frame.bottom - frame.top, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
	if (Window == nullptr) {
		return false;
	}

	Font = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
	Line = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_LEFT, scale(16), scale(16), scale(408), scale(20), Window, nullptr, GetModuleHandleW(nullptr), nullptr);
	Bar = CreateWindowExW(0, PROGRESS_CLASSW, L"", WS_CHILD | WS_VISIBLE, scale(16), scale(50), scale(408), scale(18), Window, nullptr, GetModuleHandleW(nullptr), nullptr);
	SendMessageW(Line, WM_SETFONT, reinterpret_cast<WPARAM>(Font), TRUE);
	SendMessageW(Bar, PBM_SETRANGE32, 0, 100);

	ShowWindow(Window, SW_SHOW);
	UpdateWindow(Window);
	Pump();
	return true;
}


void ProgressWindowType::Set_Line(std::wstring const & text)
{
	if (Line != nullptr) {
		SetWindowTextW(Line, text.c_str());
	}
	Pump();
}


void ProgressWindowType::Set_Percent(int percent)
{
	if (Bar == nullptr) {
		return;
	}

	bool const marquee = percent < 0;
	LONG_PTR style = GetWindowLongPtrW(Bar, GWL_STYLE);
	style = marquee ? (style | PBS_MARQUEE) : (style & ~static_cast<LONG_PTR>(PBS_MARQUEE));
	SetWindowLongPtrW(Bar, GWL_STYLE, style);
	SendMessageW(Bar, PBM_SETMARQUEE, marquee ? TRUE : FALSE, 30);
	if (!marquee) {
		SendMessageW(Bar, PBM_SETPOS, static_cast<WPARAM>(percent > 100 ? 100 : percent), 0);
	}
	Pump();
}


void ProgressWindowType::Pump(void)
{
	Pump_Pending();
}


void ProgressWindowType::Close(void)
{
	if (Window != nullptr) {
		DestroyWindow(Window);
		Window = nullptr;
		Line = nullptr;
		Bar = nullptr;
	}
}

}

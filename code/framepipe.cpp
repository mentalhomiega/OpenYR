/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "framepipe.h"

#include "dbgprint.h"
#include "win.h"

#include <algorithm>

static DWORD const FRAME_PIPE_BUFFER_BYTES = 1 << 24;

static HANDLE FramePipe = INVALID_HANDLE_VALUE;


bool Frame_Pipe_Open(char const * name, unsigned int waitms)
{
	// Overlapped so that the wait for the reader can end at a deadline.
	FramePipe = CreateNamedPipeA(name, PIPE_ACCESS_OUTBOUND | FILE_FLAG_OVERLAPPED, PIPE_TYPE_BYTE | PIPE_WAIT, 1, FRAME_PIPE_BUFFER_BYTES, 0, 0, NULL);
	if (FramePipe == INVALID_HANDLE_VALUE) {
		DebugString("framepipe: could not create %s (error %lu)\n", name, GetLastError());
		return(false);
	}
	OVERLAPPED connect = {};
	connect.hEvent = CreateEventA(NULL, TRUE, FALSE, NULL);
	bool connected = ConnectNamedPipe(FramePipe, &connect) != FALSE || GetLastError() == ERROR_PIPE_CONNECTED;
	if (!connected && GetLastError() == ERROR_IO_PENDING) {
		connected = WaitForSingleObject(connect.hEvent, waitms) == WAIT_OBJECT_0;
	}
	if (!connected) {
		DebugString("framepipe: no reader connected to %s\n", name);
		CancelIoEx(FramePipe, &connect);
		CloseHandle(FramePipe);
		FramePipe = INVALID_HANDLE_VALUE;
	}
	CloseHandle(connect.hEvent);
	return(connected);
}


bool Frame_Pipe_Write(void const * data, std::size_t size)
{
	char const * bytes = static_cast<char const *>(data);
	HANDLE const finished = CreateEventA(NULL, TRUE, FALSE, NULL);
	bool delivered = true;
	while (size > 0 && delivered) {
		OVERLAPPED write = {};
		write.hEvent = finished;
		DWORD written = 0;
		bool const started = WriteFile(FramePipe, bytes, static_cast<DWORD>(std::min<std::size_t>(size, 1u << 30)), NULL, &write) != FALSE || GetLastError() == ERROR_IO_PENDING;
		delivered = started && GetOverlappedResult(FramePipe, &write, &written, TRUE) != FALSE;
		bytes += written;
		size -= written;
	}
	if (!delivered) {
		DebugString("framepipe: the reader went away (error %lu)\n", GetLastError());
	}
	CloseHandle(finished);
	return(delivered);
}


void Frame_Pipe_Close(void)
{
	if (FramePipe == INVALID_HANDLE_VALUE) {
		return;
	}
	FlushFileBuffers(FramePipe);
	DisconnectNamedPipe(FramePipe);
	CloseHandle(FramePipe);
	FramePipe = INVALID_HANDLE_VALUE;
}

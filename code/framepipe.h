/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <cstddef>

// A window capture asked for with this path goes to the frame pipe, not to a file.
constexpr char FRAME_PIPE_CAPTURE[] = "frame-pipe";

// Creates the named pipe, such as \\.\pipe\openyr-film, and waits for its reader to connect; false when no reader came within waitms.
bool Frame_Pipe_Open(char const * name, unsigned int waitms);

// Hands the bytes to the reader, waiting for as long as it takes to read them; false when the reader has gone.
bool Frame_Pipe_Write(void const * data, std::size_t size);

// Waits until the reader has taken every byte, then closes the pipe, which ends its input.
void Frame_Pipe_Close(void);

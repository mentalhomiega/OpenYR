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

#pragma once

namespace NetGlobal
{
	struct ExpectedFile;
}

bool Send_Remote_File ( char const *file_name, bool send_to_all, bool show_progress );
bool Find_Local_Scenario (char *filename, unsigned int length, char *digest, bool official);
bool Get_File_From_Host(NetGlobal::ExpectedFile const & expected, bool show_progress, bool & other_file);

// Whether a received file has the length and the digest of the expected one.
bool Is_Expected_File(NetGlobal::ExpectedFile const & expected, void const * data, unsigned int length);

// Keeps a file the host sent. A map with the name of one the player has goes to the Received Maps folder, where Find_Local_Scenario
// finds it again, and the name finds it there for this match; anything else goes to the player's own folder.
bool Store_Received_File(char const * file_name, void const * data, unsigned int length);

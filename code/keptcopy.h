/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

// The GPU map pass keeps copies of drawing tables from pass to pass: the translator tables of ConvertClass, the alpha
// lighting remaps and the spot light shapes (docs/GPU_MAP.md, Limits). A copy is compared with its table again only
// after Kept_Tables_Changed() has been called, so code that writes such a table in place or frees its memory must
// call it. A table built in memory that was never freed needs no call.
void Kept_Tables_Changed(void);

// The number of Kept_Tables_Changed() calls so far.
unsigned Kept_Table_Generation(void);

// Whether a copy last compared with its table at the generation given must be compared again before it is used.
bool Kept_Copy_Needs_Compare(unsigned compared);

// With enabled set, every copy needs a compare whenever it is asked for, as it does with OPENYR_TABLE_COMPARE=1 or
// OPENYR_UPLOAD_CHECK=1 in the environment. Each call sets the Kept_Copy_Unannounced() count to zero.
void Kept_Copy_Set_Check(bool enabled);

// Counts a copy that differed from its table although it was compared at the current generation: a writer did not
// call Kept_Tables_Changed(). True for the first eight, which the caller logs as UPLOAD_CHECK DIFFERENCE lines.
bool Kept_Copy_Unannounced(void);

// The Kept_Copy_Unannounced() calls since the check was last enabled.
int Kept_Copy_Unannounced_Count(void);


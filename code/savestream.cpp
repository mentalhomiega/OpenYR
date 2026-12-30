/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "savestream.h"

#include "saveload.h"
#include "saveparts.h"
#include "savever.h"

#include <cstring>


unsigned int LoadedSaveVersion = 0;
int LoadedSaveRevision = SaveVersionInfo::REVISION;

// The spare room a block keeps ahead of its bytes, small enough to stay in the processor's cache while it is filled.
static std::size_t const BLOCK_STEP = 0x10000;


/// <summary>
/// Builds a save stream over the buffer given, appending to it when saving and reading
/// it from the start when loading.
/// </summary>
/// <param name="buffer">The bytes of the saved game, which must outlive this stream.</param>
/// <param name="mode">Is this stream saving or loading?</param>
SaveStreamClass::SaveStreamClass(std::vector<unsigned char> & buffer, ModeType mode) :
	Buffer(&buffer),
	Cursor(mode == MODE_SAVE ? (unsigned int)buffer.size() : 0),
	Limit((unsigned int)buffer.size()),
	Mode(mode),
	Failed(false),
	FormatVersion(mode == MODE_LOAD ? LoadedSaveVersion : ExpectedGameVersion),
	FormatRevision(mode == MODE_LOAD ? LoadedSaveRevision : SaveVersionInfo::REVISION),
	OwnerType(NULL),
	OwnerID(0)
{
}


SwizzleIDType SaveStreamClass::Number_In_Part(void const * pointer)
{
	return(Swizzler.Has_Own_ID(pointer) ? Swizzler.ID_Of(pointer) : Part->Number(*PartTable, pointer, Offset()));
}


void SaveStreamClass::Fail(void)
{
	Failed = true;
	PutEnd = Put;
}


void SaveStreamClass::Begin_Block(std::size_t room)
{
	if (Mode != MODE_SAVE || Failed || Trace != nullptr || Visitor != nullptr || Put != nullptr) {
		return;
	}
	Buffer->reserve(Cursor + room + BLOCK_STEP);
	Buffer->resize(Cursor + BLOCK_STEP);
	Put = Buffer->data() + Cursor;
	PutEnd = Buffer->data() + Buffer->size();
}


void SaveStreamClass::End_Block(void)
{
	if (Put != nullptr) {
		Cursor = Offset();
		Buffer->resize(Cursor);
		Put = nullptr;
		PutEnd = nullptr;
	}
}


/// <summary>
/// Moves the bytes of one value between the caller and the stream.
/// A load that runs out of stream in the middle of a value fails the stream rather than
/// hand back a partly read value, and every later call is ignored. A negative length is
/// a count that wrapped, and fails the same way.
/// </summary>
void SaveStreamClass::Serialize_Checked(void * data, int length, std::source_location const & where)
{
	if (Failed) {
		return;
	}
	if (length < 0) {
		Fail();
		return;
	}
	if (length == 0) {
		return;
	}

	unsigned char * const bytes = (unsigned char *)data;

	if (Put != nullptr) {
		std::size_t const at = Offset();
		Buffer->resize(at + (std::size_t)length + BLOCK_STEP);
		Put = Buffer->data() + at;
		PutEnd = Buffer->data() + Buffer->size();
		memcpy(Put, bytes, (std::size_t)length);
		Put += length;
	} else if (Mode == MODE_SAVE) {
		if (Trace != nullptr) {
			Trace->push_back({Cursor, where.file_name(), where.line(), MemberFile, MemberLine});
		}
		Buffer->insert(Buffer->end(), bytes, bytes + length);
		Cursor = (unsigned int)Buffer->size();
	} else {
		// The bound is the record being read rather than the whole stream, so a member that
		// reads more than its own is refused instead of quietly spending the bytes of the
		// record after it.
		if ((unsigned int)length > Limit - Cursor) {
			Failed = true;
			return;
		}
		memcpy(bytes, Buffer->data() + Cursor, (std::size_t)length);
		Cursor += (unsigned int)length;
	}
}


// A saver patches a length it could not know until the record was written.
void SaveStreamClass::Overwrite_Bytes(unsigned int offset, void const * data, int length)
{
	if (Failed || Mode != MODE_SAVE || length <= 0) {
		return;
	}
	unsigned int const written = Offset();
	if (offset > written || (unsigned int)length > written - offset) {
		Fail();
		return;
	}
	memcpy(Buffer->data() + offset, data, (std::size_t)length);
}

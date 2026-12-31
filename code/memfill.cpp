/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "memfill.h"

#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <new>


static int const NO_FILL = -1;
static int const FILL_UNREAD = -2;

// The free stack that is filled. The main thread has 1 MB.
static std::size_t const STACK_FILL_SIZE = 256 * 1024;


// Constructors that run before WinMain allocate too, so the variable is read at the first call.
static int Fill_Byte(void)
{
	static constinit int _byte = FILL_UNREAD;

	if (_byte == FILL_UNREAD) {
		char const * const value = std::getenv("OPENYR_MEMORY_FILL");
		_byte = value != nullptr && value[0] != '\0' ? static_cast<int>(std::strtoul(value, nullptr, 16) & 0xFF) : NO_FILL;
	}
	return(_byte);
}


// Apart from its caller, so that a game without the variable does not reserve the room.
#ifdef _MSC_VER
__declspec(noinline)
#endif
static void Fill_Free_Stack(int byte)
{
	unsigned char volatile room[STACK_FILL_SIZE];
	std::memset(const_cast<unsigned char *>(room), byte, sizeof(room));
	(void)room[0];
}


void Memory_Fill_Free_Stack(void)
{
	int const byte = Fill_Byte();
	if (byte != NO_FILL) {
		Fill_Free_Stack(byte);
	}
}


// AddressSanitizer brings its own operator new and fills fresh blocks itself.
#ifndef __SANITIZE_ADDRESS__

void * operator new(std::size_t size)
{
	for (;;) {
		if (void * const block = std::malloc(size != 0 ? size : 1)) {
			int const byte = Fill_Byte();
			if (byte != NO_FILL) {
				std::memset(block, byte, size);
			}
			return(block);
		}
		std::new_handler const handler = std::get_new_handler();
		if (handler == nullptr) throw std::bad_alloc();
		handler();
	}
}


void operator delete(void * block) noexcept
{
	std::free(block);
}

#endif

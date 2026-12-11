/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Bounds for reading the depth shape (BUILDNGZ.SHP) under one RLE blit. A building's depth window
// can run past the shape's last row, for example while the building is built up, and cells outside
// the shape belong to other memory. Such a window is read from a copy with 0 in those cells, which
// is the shape's value for no depth offset.

#pragma once

#include <algorithm>
#include <cstddef>

#include "shapeset.h"

inline bool Z_Shape_Window_Fits(int shape_width, int shape_height, int x, int y, int width, int height)
{
	return x >= 0 && y >= 0 && x + width <= shape_width && y + height <= shape_height;
}


// Copies the width x height window at (x, y) of a shape stored with rows shape_width bytes apart.
// Cells outside the shape, or every cell when shape is NULL, are copied as 0.
inline void Z_Shape_Window_Copy(signed char const * shape, int shape_width, int shape_height, int x, int y, int width, int height, signed char * window)
{
	for (int row = 0; row < height; row++) {
		for (int column = 0; column < width; column++) {
			int const shape_x = x + column;
			int const shape_y = y + row;
			bool const inside = shape != NULL && shape_x >= 0 && shape_x < shape_width && shape_y >= 0 && shape_y < shape_height;
			window[row * width + column] = inside ? shape[shape_y * shape_width + shape_x] : 0;
		}
	}
}


// The bytes a depth shape's memory needs for a frame to be read as width x height plain bytes from its data offset,
// when that reaches past the file's size. A frame of an RLE compressed shape is shorter than that.
inline std::size_t Z_Shape_Padded_Size(std::size_t file_size, std::size_t data_offset, int width, int height)
{
	return std::max(file_size, data_offset + (std::size_t)std::max(width, 0) * (std::size_t)std::max(height, 0));
}


// The bytes of memory a depth shape file of file_size bytes needs, or 0 when the file is not a usable shape: too short for its
// header or frame table, or with a frame whose data starts outside the file. Every frame is then safe to read.
inline std::size_t Z_Shape_File_Memory_Size(ShapeSet const & shape, std::size_t file_size)
{
	if (file_size < sizeof(ShapeSet) || shape.Get_Count() < 0) {
		return 0;
	}
	if ((file_size - sizeof(ShapeSet)) / 24 < (std::size_t)shape.Get_Count()) {
		return 0;
	}
	std::size_t padded = file_size;
	for (int frame = 0; frame < shape.Get_Count(); frame++) {
		char const * const data = (char const *)shape.Get_Data(frame);
		if (data == NULL) {
			continue;
		}
		std::size_t const offset = (std::size_t)(data - (char const *)&shape);
		if ((std::ptrdiff_t)(data - (char const *)&shape) < 0 || offset > file_size) {
			return 0;
		}
		Rect const rect = shape.Get_Rect(frame);
		padded = Z_Shape_Padded_Size(padded, offset, rect.Width, rect.Height);
	}
	return padded;
}

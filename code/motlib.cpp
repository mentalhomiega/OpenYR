/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "motlib.h"

#include "dbgprint.h"
#include "wwfile.h"

#include "voxel.hh"


/// <summary>
/// Default constructor for the motion library.
/// This creates an empty library, ready to have an animation read into it.
/// </summary>
MotionLibrary::MotionLibrary() :
	LoadFailed(false),
	LayerCount(0),
	FrameCount(0),
	LayerMatrices(NULL)
{

}


/// <summary>
/// Constructor for the motion library that loads from a file.
/// This routine will read the animation held in the file specified.
/// </summary>
/// <remarks>A failure is recorded rather than reported, so check Load_Failed before
/// using the library.</remarks>
MotionLibrary::MotionLibrary(FileClass & file) :
	LoadFailed(false),
	LayerCount(0),
	FrameCount(0),
	LayerMatrices(NULL)
{
	if (!Read_File(file)) {
		LoadFailed = true;
	}
}


/// <summary>
/// Destructor for the motion library.
/// This will free the animation data that the library is holding.
/// </summary>
MotionLibrary::~MotionLibrary()
{
	Clear();
}


/// <summary>
/// Reads a voxel animation from the file specified.
/// This routine loads the per layer transformation matrices for every frame of the
/// animation. Anything this library was previously holding is discarded first, and the
/// file is closed before returning.
/// </summary>
/// <returns>bool; Was the animation read successfully?</returns>
BOOL MotionLibrary::Read_File(FileClass & file)
{
	Clear();

	bool result = file.Open(FileClass::READ) != 0;
	if (!result) {
		return(false);
	}

	VoxelAnimFileHeaderStruct header;

	if (file.Read(&header, sizeof(header)) != sizeof(header)) {
		DebugString("HVA %s rejected: its header is cut short\n", file.File_Name());
		file.Close();
		return(false);
	}

	// The counts are the file's claims. An animation needs a frame of at least one layer, and
	// its layer names and matrices must lie in the file: a count the file cannot back would
	// size the matrix table from nothing.
	long long const file_size = file.Size();
	long long const matrix_size = 12 * sizeof(float);
	long long const matrices = (long long)header.LayerCount * (long long)header.FrameCount;
	if (header.LayerCount <= 0 || header.FrameCount <= 0 || matrices > file_size / matrix_size
		|| (long long)sizeof(header) + (long long)MAX_VOXEL_NAME_LENGTH * header.LayerCount + matrices * matrix_size > file_size) {
		DebugString("HVA %s rejected: %d sections and %d frames, which its %lld bytes cannot hold\n", file.File_Name(), (int)header.LayerCount, (int)header.FrameCount, file_size);
		file.Close();
		return(false);
	}

	LayerCount = header.LayerCount;
	FrameCount = header.FrameCount;


	int count = LayerCount * FrameCount;
	LayerMatrices = new Matrix3D[count];

	if (LayerMatrices == NULL) {
		LayerMatrices = NULL;
		file.Close();
		return(false);
	}

	file.Seek(MAX_VOXEL_NAME_LENGTH * LayerCount);

	for (unsigned frame = 0; frame < FrameCount; frame++) {
		for (unsigned layer = 0; layer < LayerCount; layer++) {
			float m[12];
			if (file.Read(&m, sizeof(m)) == sizeof(m)) {
				LayerMatrices[layer + frame * LayerCount] = Matrix3D(m);
			} else {
				file.Close();
				Clear();
				return(false);
			}
		}
	}

	file.Close();
	return(true);
}


/// <summary>
/// Scales the translation of every layer matrix.
/// Use this routine to bring an animation into the coordinate scale that the voxel
/// drawer expects. Only the translation part of each matrix is affected, so the layers
/// keep their orientation.
/// </summary>
void MotionLibrary::Scale(float scale)
{
	for (unsigned frame = 0; frame < FrameCount; frame++) {
		for (unsigned layer = 0; layer < LayerCount; layer++) {
			LayerMatrices[layer + frame * LayerCount][0].W = scale * LayerMatrices[layer + frame * LayerCount][0].W;
			LayerMatrices[layer + frame * LayerCount][1].W = scale * LayerMatrices[layer + frame * LayerCount][1].W;
			LayerMatrices[layer + frame * LayerCount][2].W = scale * LayerMatrices[layer + frame * LayerCount][2].W;
		}
	}
}


/// <summary>
/// Frees the layer transformation matrices.
/// This routine is used to release the animation data before another file is read into
/// this library, and by the destructor.
/// </summary>
void MotionLibrary::Clear()
{
	if (LayerMatrices != NULL) {
		delete [] LayerMatrices;
	}
	LayerMatrices = NULL;
	LayerCount = 0;
	FrameCount = 0;
}


void MotionLibrary::Add_Layers(int count)
{
	unsigned int const wanted = (unsigned int)count;
	if (LayerMatrices == NULL || wanted <= LayerCount) {
		return;
	}
	Matrix3D * const matrices = new Matrix3D[wanted * FrameCount];
	for (unsigned int frame = 0; frame < FrameCount; frame++) {
		for (unsigned int layer = 0; layer < wanted; layer++) {
			matrices[layer + frame * wanted] = layer < LayerCount ? LayerMatrices[layer + frame * LayerCount] : Matrix3D(true);
		}
	}
	delete [] LayerMatrices;
	LayerMatrices = matrices;
	LayerCount = wanted;
}

/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "motlib.h"
#include "stbuffer.h"
#include "voxlib.h"

template<class INDEX, class T> class IndexClass;
class Matrix3D;
class Vector3;

struct VoxelDataStruct
{
	VoxelDataStruct(void)
	{
		VoxLib = NULL;
		MotLib = NULL;
	}

	~VoxelDataStruct(void); /// lives in object.cpp

	/*
	 * This points to the voxel model loaded from the object's VXL file, or NULL when the
	 * object has no voxel imagery at all. It holds the voxels themselves, gathered into
	 * the layers that make up the model.
	 */
	VoxelLibrary * VoxLib;

	/*
	 * This points to the layer transforms loaded from the object's HVA file, which place
	 * each of the model's layers for a given frame of animation. An object is only drawn as
	 * a voxel when both libraries are on hand.
	 */
	MotionLibrary * MotLib;
};

// Loads the model and motion file of that name, which has no extension, in place of what data holds. When either cannot be
// read, data is left empty and the result is false. A motion file with fewer sections than the model leaves the rest unmoved.
bool Load_Voxel_Pair(char const * root, VoxelDataStruct & data);

struct VoxelCacheStruct
{
	/// Unused
	short X;
	short Y;
	unsigned short Width;
	unsigned short Height;
	void * Buffer;
};

typedef IndexClass<int, StaticBufferClass::Entry *> VoxelIndexClass;

extern bool UseVoxelCache;
extern Vector3 VoxelShadowLightVector;
extern float VoxelLightAngle;
extern Vector3 VoxelLightSource;
extern float VoxelCameraAngle;
extern Matrix3D VoxelCameraMatrix;
extern StaticBufferClass VoxelStaticBuffer;

// The pictures TechnoClass::Draw_Voxel keeps for types with DisableVoxelCache=yes: how many are kept now, and how
// many draws used one and how many checks failed since the game started. While the check is on, each draw that
// uses a kept picture renders the body again and logs "EXACT VOXEL CHECK DIFFERENCE" when the two differ.
// OPENYR_EXACT_VOXEL_CHECK=1 turns the check on from the start.
struct ExactVoxelStats
{
	int Kept;
	int Hits;
	int Differences;
};
void Exact_Voxel_Check_Set(bool on);
ExactVoxelStats Exact_Voxel_Stats(void);

extern const float DefaultLightAngle;
extern const float DefaultCameraAngle;

inline void Set_Voxel_Camera_Angle(float angle)
{
	VoxelCameraAngle = angle;
	VoxelCameraMatrix.Make_Identity();
}

inline void Set_Voxel_Light_Angle(float angle)
{
	Matrix3D mtx(true);
	VoxelLightAngle = angle;
	mtx.Rotate_Y(angle);
	VoxelLightSource = mtx * Vector3(-1, 0, 0);
	VoxelShadowLightVector = Vector3(-6 * VoxelLightSource.X, 0, 0);
}

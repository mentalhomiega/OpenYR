/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "matrix3d.h"
#include "rgb.h"
#include "voxdrsys.h"
#include "voxel.h"
#include "win.h"

#include "voxel.hh"

#include <vector>

/// One voxel of a layer, as its column stores it.
struct StockVoxel {
	unsigned char X;
	unsigned char Y;
	unsigned char Z;
	unsigned char Colour;
	unsigned char Normal;
};

/*
 * The stock corrections to voxel layers (stockartfixes.cpp), which the game registers when it starts. A voxel library
 * consults them after it loads a file; a program that registers none, such as a test tool, gets the file as stored.
 * Possible says whether any correction names the file. Fix removes voxels from one layer's list, column by column with
 * the lowest Z first in each, and returns whether any went.
 */
struct StockVoxelFixes {
	bool (*Possible)(char const * file_name);
	bool (*Fix)(char const * file_name, int layer, unsigned char x_size, unsigned char y_size, unsigned char z_size, std::vector<StockVoxel> & voxels);
};
extern StockVoxelFixes VoxelStockFixes;

class FileClass;
class Vector3;


class VoxelLibrary
{
	public:
		struct LayerStruct
		{
			/*
			 * This is the index of the layer's first info record within the library's info
			 * table. Any further records belonging to the layer follow it in sequence.
			 */
			int InfoIndex;

			/// Unused
			int Unused1;
			unsigned char Unused2;
		};

		struct LayerInfoStruct
		{
			/*
			 * This points to the layer's table of span offsets, one entry per column of its
			 * X by Y footprint, with -1 marking an empty column. The file stores it as an
			 * offset from the start of the voxel body, which loading rebases onto the data.
			 */
			unsigned char * StartOffset;

			/*
			 * This points to the matching span table used when the drawing order walks the
			 * layer in reverse. The shadow drawer reads this one alone, only to learn which
			 * columns hold any voxels at all.
			 */
			unsigned char * EndOffset;

			/*
			 * This points to the run length encoded voxel data itself. The span tables give
			 * each column's position within it.
			 */
			unsigned char * DataOffset;

			/*
			 * This is the scale the layer was built at. The object's motion library is
			 * scaled by it at load time, which brings the animation into voxel scale.
			 */
			float Scale;

			/*
			 * This is the layer's placement transform, converted into the engine's matrix
			 * layout as the file is read. The animation supplies a matrix per layer per
			 * frame, so nothing consults this copy.
			 */
			Matrix3D Transform;

			/*
			 * These are the eight corners of the layer's bounding box, expanded at load time
			 * from the two opposite corners the file stores. The drawer transforms them to
			 * find the anchor corner, which decides the order the voxels are walked in.
			 */
			Vector3 BoxCorner[VOXEL_BOUNDS_COUNT];

			/*
			 * These are the dimensions of the layer, measured in voxels.
			 */
			unsigned char XSize;
			unsigned char YSize;
			unsigned char ZSize;

			/*
			 * This specifies which of the normal tables the layer's voxels index (1 - 4). If
			 * it is zero, then the layer has no usable normals and is drawn without lighting.
			 */
			unsigned char NormalType;
		};

	public:
		VoxelLibrary(void);
		VoxelLibrary(FileClass & file, int load_file_palette = false);
		~VoxelLibrary(void);

		void Clear(void);
		int Read_File(FileClass & file, int load_file_palette = false);

		LayerStruct const & Get_Layer(int layer);
		LayerInfoStruct const & Get_Layer_Info(int layer, int info);

		Vector3 Get_Bounding_Box_Center(int layer, int info);
		int Memory_Used(void);
		void Render_Object(VoxelRenderStruct & voxel, Vector3 & center);
		VoxelDrawSetup Setup_Object(VoxelRenderStruct const & voxel, Vector3 const & center);
		void Render_Shadow(VoxelShadowRenderStruct & voxel, Vector3 & center);
		VoxelDrawSetup Setup_Shadow(VoxelShadowRenderStruct const & voxel, Vector3 const & center);
		void Compute_Bounding_Box(void);

		// The voxels of a layer's info record, for the stock corrections and for tests.
		unsigned int Voxel_Count(int info) const;

		bool Load_Failed(void) const { return(LoadFailed); }
		unsigned int Get_Layer_Count(void) const { return(LayerCount); }

		// Differs for every load, so a GPU copy of the layers can tell this library from a later one at the same address.
		unsigned Get_Serial(void) const { return(Serial); }
		unsigned int Get_Layer_Info_Count(void) const { return(LayerInfoCount); }
		int Get_Data_Size(void) const { return(DataSize); }

	private:
		int Empty_Broken_Columns(void);
		void Apply_Stock_Fixes(char const * file_name);
		std::vector<StockVoxel> Decode_Layer(unsigned int info) const;
		void Replace_Layer_Voxels(unsigned int info, std::vector<StockVoxel> const & voxels);

		/*
		 * If the voxel object could not be read out of its file, then this flag will be true.
		 * The library is left empty in that case, so a caller must check it before drawing.
		 */
		bool LoadFailed;
		unsigned Serial;

		unsigned int LayerCount;		/// Layer header count.
		unsigned int LayerInfoCount;	/// Layer info count (these info can be reused).
		int DataSize;					/// Size of body data.
		LayerStruct * LayerHeaders;		/// Layer headers.
		LayerInfoStruct * LayerInfos;	/// Layer info data.
		unsigned char * Data;			/// Section body data.
};

void Precalculate_Normal_Lookup(Vector3 const & light, int normal_type, float shade_scale);
void Precalculate_Normal_Lookup(Vector3 const & light, Vector3 const & viewer, float specular_strength, int normal_type, float shade_scale);
int Find_Closest_Normal(Vector3 const & surface_normal, int normal_type);
void Init_Normal_Lookup(void);

class VoxelPaletteLibrary
{
	friend class VoxelLibrary;

	public:
		VoxelPaletteLibrary(RGBStruct * rgb, void * lut);
		~VoxelPaletteLibrary(void);

		int Read_Colors(FileClass & file);

		int Read_File(FileClass & file);
		int Write_File(FileClass & file);

	private:
		void Calculate_Lookup_Table(float *scale = NULL, int lut_count = 0);
		unsigned char Closest_Color(float red, float green, float blue) const;
		unsigned char Closest_Color(float red, float green, float blue, bool is_remap) const;

	public:
		/*
		 * This is the header of the palette library. It names the palette range reserved for
		 * house colors and the number of brightness steps the shading tables hold.
		 */
		VPLHeaderStruct Header;
	private:
		/*
		 * This points to the 256 color palette that every voxel is drawn from. It is either
		 * the buffer the creator supplied or one the library allocated for itself.
		 */
		RGBStruct * Colors;

		/*
		 * This points to the shading tables, one run of 256 palette entries per brightness
		 * step. The drawing routines shade a voxel by looking its color up in the run its
		 * lighting picks, rather than computing the shaded color a pixel at a time.
		 */
		unsigned char *LUT;

		/*
		 * These flags record which of the two buffers this library allocated for itself. A
		 * buffer the creator supplied is left alone when the library is destroyed.
		 */
		BOOL ColorsAllocated;
		BOOL LUTAllocated;

	enum {
		VPL_NUM_COLORS = 256,
		VPL_NUM_ENTRIES = 32,
	};
};

// The number of normals in each normal table, by NormalType.
extern int VoxelNormalTableEntryCount[];

extern "C" {
extern short VoxelPixelDeltaTable[VOXEL_BITMAP_WIDTH][2];
extern unsigned char VoxelNormalTranslateTable[VOXEL_PALETTE_SIZE];
}

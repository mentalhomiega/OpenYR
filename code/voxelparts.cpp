/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Ext/TechnoType/Hooks.MatrixOp.cpp
// and src/Ext/Unit/Body.cpp, GPL-3.0-only.

#include "always.h"

#include "phobosdraw.h"

#include "_map.h"
#include "_rules.h"
#include "_tactica.h"
#include "gpudraw.h"
#include "motlib.h"
#include "phobosdrawrules.h"
#include "phobosgeneral.h"
#include "rules.h"
#include "tactical.h"
#include "unit.h"
#include "unittype.h"
#include "voxel.h"

#include <algorithm>
#include <numeric>
#include <vector>


namespace
{
	// The turret and barrel voxels the vehicle shows now: those of its weapon for a type with a turret for each.
	void Shown_Turret(UnitClass const & unit, VoxelDataStruct const * & turret, VoxelDataStruct const * & barrel)
	{
		UnitTypeClass const & type = *unit.Class;
		turret = &type.AuxVoxel;
		barrel = &type.AuxVoxel2;
		if (type.Has_Multiple_Turrets() && !type.IsGattling) {
			int const index = unit.CurrentTurretNumber >= 0 && unit.CurrentTurretNumber < TechnoTypeClass::WEAPON_SLOT_COUNT ? unit.CurrentTurretNumber : 0;
			if (type.ChargerTurrets[index].VoxLib != NULL && type.ChargerTurrets[index].MotLib != NULL) {
				turret = &type.ChargerTurrets[index];
				barrel = &type.ChargerBarrels[index];
			}
		}
	}


	bool Is_Loaded(VoxelDataStruct const & voxel)
	{
		return(voxel.VoxLib != NULL && voxel.MotLib != NULL);
	}


	// Where the turrets and barrels of a vehicle stand now. Turret and barrel zero are the vehicle's own.
	class TurretPlaces
	{
		public:
			TurretPlaces(UnitClass const & unit, Matrix3D const & body, double scale) : Unit(unit), Type(*unit.Class), Keys(Type.DrawArt), Body(body), Scale(scale),
				View(Get_Isometric_View_Matrix()), IsRecoiling(unit.Is_Drawing_Recoil())
			{
				Origin = (View * Body).Get_Translation();
			}

			int Turret_Count(void) const {return((int)Keys.Extra.Turrets.size() + 1);}
			int Barrel_Count(void) const {return((int)Keys.Extra.Barrels.size() + 1);}
			TPoint3D<int> Turret_Offset(int turret) const {return(turret > 0 ? Keys.Extra.Turrets[turret - 1] : TPoint3D<int>(Type.TurretOffset, 0, 0));}
			int Barrel_Offset(int barrel) const {return(barrel > 0 ? Keys.Extra.Barrels[barrel - 1] : Keys.BarrelOffset);}

			float Turret_Travel(int turret) const {return(Travel(Unit.TurretRecoil, Unit.ExtraTurretRecoil, turret));}
			float Barrel_Travel(int turret, int barrel) const {return(Travel(Unit.BarrelRecoil, Unit.ExtraBarrelRecoil, barrel + turret * Barrel_Count()));}

			Matrix3D Turret(int turret) const
			{
				TPoint3D<int> const place = Turret_Offset(turret);
				double const units = VOXEL_UNITS_PER_LEPTON / Scale;
				Matrix3D matrix = Body;
				matrix.Translate((float)(place.X * units), (float)(place.Y * units), (float)(place.Z * units));
				matrix.Rotate_Z(GpuDraw_Facing_Radian(Unit.SecondaryFacing.Current()) - GpuDraw_Facing_Radian(Unit.PrimaryFacing.Current()));
				matrix.Translate_X(-Turret_Travel(turret));
				return(matrix);
			}

			// A barrel turns up and down about the origin of its turret.
			Matrix3D Barrel(Matrix3D matrix, int turret, int barrel) const
			{
				matrix.Translate(-Origin);
				matrix.Rotate_Y(-Unit.BarrelPitch.Current().As_Radian32());
				matrix.Translate_Y((float)(Barrel_Offset(barrel) * VOXEL_UNITS_PER_LEPTON));
				matrix.Translate_X(-Barrel_Travel(turret, barrel));
				matrix.Translate(Origin);
				return(matrix);
			}

		private:
			float Travel(TechnoRecoilState const & own, std::vector<TechnoRecoilState> const & extra, int index) const
			{
				if (!IsRecoiling || index > (int)extra.size()) {
					return(0.0f);
				}
				return(index > 0 ? extra[index - 1].TravelSoFar : own.TravelSoFar);
			}

			UnitClass const & Unit;
			UnitTypeClass const & Type;
			TechnoDrawArtKeys const & Keys;
			Matrix3D const Body;
			double const Scale;

		public:
			Matrix3D const View;

		private:
			bool const IsRecoiling;
			Vector3 Origin;
	};


	std::vector<int> Numbered(int count)
	{
		std::vector<int> list(count);
		std::iota(list.begin(), list.end(), 0);
		return(list);
	}
}


/// <summary>
/// Pushes back the turret and the barrel the shot of a vehicle with more than one comes from.
/// </summary>
/// <returns>False when the vehicle has no others, and its own are to be pushed back.</returns>
bool UnitClass::Start_Extra_Recoil(void)
{
	ExtraTurretKeys const & keys = Class->DrawArt.Extra;
	if (!keys.Is_Any()) {
		return(false);
	}
	int const turrets = (int)keys.Turrets.size();
	int const barrels = (int)keys.Barrels.size();
	ExtraTurretRecoil.resize(turrets);
	ExtraBarrelRecoil.resize((turrets + 1) * (barrels + 1) - 1);
	int const turret = PhobosDrawRules::Turret_Of_Shot(BurstIndex, keys.BurstPerTurret, turrets);
	int const barrel = PhobosDrawRules::Barrel_Of_Shot(BurstIndex, turrets, barrels);
	(turret > 0 ? ExtraTurretRecoil[turret - 1] : TurretRecoil).Fire(Class->TurretRecoilControl);
	(barrel > 0 ? ExtraBarrelRecoil[barrel - 1] : BarrelRecoil).Fire(Class->BarrelRecoilControl);
	return(true);
}


void UnitClass::Extra_Recoil_AI(void)
{
	for (TechnoRecoilState & part : ExtraTurretRecoil) {
		part.Update(Class->TurretRecoilControl);
	}
	for (TechnoRecoilState & part : ExtraBarrelRecoil) {
		part.Update(Class->BarrelRecoilControl);
	}
}


/// <summary>
/// Do the turrets and barrels of this voxel vehicle move back as it fires? gamemd does not move them, and Phobos does.
/// </summary>
bool UnitClass::Is_Drawing_Recoil(void) const
{
	return(Class->IsTurretRecoil && (Are_Phobos_Rules() || Class->DrawArt.Extra.Is_Any()));
}


/// <summary>
/// Draws the turrets and barrels of a voxel vehicle whose type has keys for them, the far ones first. A part that has moved back and
/// one that is not the vehicle's own is drawn without a cache key.
/// </summary>
/// <param name="body">The matrix of the body, without the view.</param>
void UnitClass::Draw_Turrets(Matrix3D const & body, TurretDrawing const & drawing) const
{
	TurretPlaces const places(*this, body, 1.0);
	int const facing = SecondaryFacing.Current().As_Dir4();
	bool const is_barrel_over = Class->DrawArt.IsBarrelOver.value_or(facing != 0 && facing != 3);

	std::vector<int> turrets = Numbered(places.Turret_Count());
	if (turrets.size() > 1) {
		std::vector<Point2D> pixels(turrets.size());
		for (int const turret : turrets) {
			TacticalMap->Coord_To_Pixel(FLH_Coord(places.Turret_Offset(turret), false), pixels[turret]);
		}
		std::stable_sort(turrets.begin(), turrets.end(), [&](int first, int second) {
			int const first_height = places.Turret_Offset(first).Z;
			int const second_height = places.Turret_Offset(second).Z;
			if (first_height != second_height) {
				return(first_height < second_height);
			}
			if (pixels[first].Y != pixels[second].Y) {
				return(pixels[first].Y < pixels[second].Y);
			}
			return(pixels[first].X < pixels[second].X);
		});
	}
	std::vector<int> barrels = Numbered(Is_Loaded(drawing.Barrel) ? places.Barrel_Count() : 0);
	bool const is_right = facing == 0 || facing == 1;
	std::stable_sort(barrels.begin(), barrels.end(), [&](int first, int second) {
		int const first_offset = places.Barrel_Offset(first);
		int const second_offset = places.Barrel_Offset(second);
		return(is_right ? first_offset > second_offset : first_offset < second_offset);
	});

	for (int const turret : turrets) {
		Matrix3D const turret_matrix = places.Turret(turret);
		bool const is_still = turret == 0 && places.Turret_Travel(turret) == 0.0f;
		auto const draw_turret = [&]() {
			Draw_Voxel(drawing.Turret, drawing.TurretFrame, is_still ? drawing.TurretKey : -1, &Class->AuxVoxelIndex, drawing.Clip, drawing.Place,
				places.View * turret_matrix, drawing.Brightness, drawing.Flags);
		};
		if (is_barrel_over) {
			draw_turret();
		}
		for (int const barrel : barrels) {
			bool const is_cached = is_still && barrel == 0 && places.Barrel_Travel(turret, barrel) == 0.0f;
			Draw_Voxel(drawing.Barrel, 0, is_cached ? drawing.BarrelKey : -1, &Class->AuxVoxel2Index, drawing.Clip, drawing.Place,
				places.View * places.Barrel(turret_matrix, turret, barrel), drawing.Brightness, drawing.Flags);
		}
		if (!is_barrel_over) {
			draw_turret();
		}
	}
}


/// <summary>
/// Draws the shadows of the turrets and barrels of a voxel vehicle.
/// </summary>
/// <param name="body">The matrix of the shadow of the body, without the view.</param>
/// <param name="scale">The scale the matrix has.</param>
void UnitClass::Draw_Turret_Shadows(Matrix3D const & body, double scale, Rect const & cliprect, Point2D const & place) const
{
	VoxelDataStruct const * turret;
	VoxelDataStruct const * barrel;
	Shown_Turret(*this, turret, barrel);
	if (!Is_Loaded(*turret)) {
		return;
	}
	TurretPlaces const places(*this, body, scale);
	for (int index = 0; index < places.Turret_Count(); index++) {
		Matrix3D const matrix = places.Turret(index);
		Draw_Voxel_Shadow(*turret, 0, -1, NULL, cliprect, place, places.View * matrix, true, TurretAnimFrame % std::max(turret->MotLib->Get_Frame_Count(), 1));
		for (int part = 0; Is_Loaded(*barrel) && part < places.Barrel_Count(); part++) {
			Draw_Voxel_Shadow(*barrel, 0, -1, NULL, cliprect, place, places.View * places.Barrel(matrix, index, part), true);
		}
	}
}


/// <summary>
/// Does the shadow of this voxel object need Draw_Keyed_Shadow? It is the plain one without the Phobos keys.
/// </summary>
bool FootClass::Is_Shadow_Keyed(TechnoTypeClass const & image, int height) const
{
	TechnoDrawArtKeys const & keys = image.DrawArt;
	if (keys.Is_Shadow_Keyed() || Rule->DrawVisuals.IsTurretShadowed) {
		return(true);
	}
	bool is_changing;
	return(Air_Shadow_Scale(*this, image, height, is_changing) != 1.0);
}


/// <summary>
/// Draws the shadow of a voxel vehicle or aircraft by the Phobos keys: the parts of the body that cast it and the frame of each, its
/// scale in the air, and the shadow of the turrets.
/// </summary>
/// <param name="image">The type the object is drawn as.</param>
/// <param name="matrix">The matrix of the shadow, without the view.</param>
/// <param name="key">The cache key of the plain shadow of that matrix.</param>
void FootClass::Draw_Keyed_Shadow(TechnoTypeClass const & image, VoxelIndexClass * cache, Matrix3D matrix, int key, int height, Rect const & cliprect, Point2D const & place) const
{
	TechnoDrawArtKeys const & keys = image.DrawArt;
	bool is_changing = false;
	double const scale = Air_Shadow_Scale(*this, image, height, is_changing);
	if (scale != 1.0) {
		matrix.Scale((float)scale);
	}
	Matrix3D const shown = Get_Isometric_View_Matrix() * matrix;
	auto const draw = [&](int layer, int frame, bool is_cached) {
		if (layer >= 0 && layer < image.Voxel.MotLib->Get_Layer_Count()) {
			int const frames = std::max(image.Voxel.MotLib->Get_Frame_Count(), 1);
			Draw_Voxel_Shadow(image.Voxel, layer, is_cached && !is_changing && frame >= 0 ? key : -1, cache, cliprect, place, shown, true, (frame >= 0 ? frame : TotalFramesWalked) % frames);
		}
	};
	if (keys.ShadowLayers.empty()) {
		draw(image.ShadowIndex, keys.ShadowFrame, true);
	}
	for (std::size_t index = 0; index < keys.ShadowLayers.size(); index++) {
		bool const has_frame = keys.ShadowLayerFrames.size() == keys.ShadowLayers.size();
		draw(keys.ShadowLayers[index], has_frame ? keys.ShadowLayerFrames[index] : -1, false);
	}
	if (RTTI == RTTI_UNIT && image.IsTurretEquipped && keys.IsTurretShadowed.value_or(Rule->DrawVisuals.IsTurretShadowed)) {
		static_cast<UnitClass const *>(this)->Draw_Turret_Shadows(matrix, scale, cliprect, place);
	}
}

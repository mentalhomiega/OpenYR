/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "drawkey.h"

#include "_map.h"
#include "_rect.h"
#include "_rtti.h"
#include "_tactica.h"
#include "aircraft.h"
#include "anim.h"
#include "building.h"
#include "bullet.h"
#include "cell.h"
#include "dbgprint.h"
#include "fnv.h"
#include "goptions.h"
#include "gpudraw.h"
#include "house.h"
#include "infantry.h"
#include "ion.h"
#include "keptcopy.h"
#include "loco.h"
#include "logic.h"
#include "object.h"
#include "objtype.h"
#include "particle.h"
#include "partsys.h"
#include "perfstat.h"
#include "tactical.h"
#include "terrain.h"
#include "tracker.h"
#include "unit.h"
#include "vanim.h"
#include "voxlib.h"
#include "watchview.h"
#include "wave.h"
#include "zbuffer.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

namespace {

// The values of one recorded blit that the check compares, without the places of its data in the pass's arenas,
// which differ from pass to pass. The values from KEY_PLACE_FIRST on say where and at what depth it is drawn; the
// others say what is drawn.
enum KeyField
{
	KEY_KIND, KEY_ZREAD, KEY_TRANSLATOR, KEY_ALPHA_REMAP, KEY_MASK, KEY_WIDTH, KEY_HEIGHT, KEY_ALPHA_LEVEL, KEY_COLOUR, KEY_BRIGHTEN, KEY_LINE,
	KEY_LINE_KIND, KEY_FADE, KEY_FLAGS, KEY_PREDATOR, KEY_Z_NUMERATOR, KEY_Z_DENOMINATOR, KEY_Z_WRAP, KEY_TINT, KEY_PICTURE, KEY_Z_SHAPE,
	KEY_VOXEL_AREA, KEY_VOXEL_SHIFT, KEY_VOXEL_OFFSET, KEY_VOXEL_LIGHTING, KEY_VOXEL_PIECES, KEY_VOXEL_DEST,
	KEY_PLACE_FIRST,
	KEY_X = KEY_PLACE_FIRST, KEY_Y, KEY_Z_FIRST, KEY_Z_FRACTION,
	KEY_FIELD_COUNT
};

char const * const KEY_FIELD_NAMES[KEY_FIELD_COUNT] = {
	"blit kind", "depth test", "translator", "lighting remap", "mask", "width", "height", "alpha level", "fill colour", "spot light", "line",
	"line kind", "fade", "flags", "predator offset", "depth numerator", "depth denominator", "depth wrap", "tint", "picture", "depth shape",
	"voxel area", "voxel shift", "voxel offset", "voxel lighting", "voxel pieces", "voxel piece place",
	"x", "y", "depth", "depth fraction"
};

struct KeyBlit
{
	std::uint64_t Fields[KEY_FIELD_COUNT];
};

// The values of one emissive plane write that the check compares; the blit is counted from the object's first.
enum MaskField
{
	MASK_KIND, MASK_X, MASK_Y, MASK_WIDTH, MASK_HEIGHT, MASK_VALUE, MASK_DEPTH, MASK_BLIT, MASK_VALUES,
	MASK_FIELD_COUNT
};

char const * const MASK_FIELD_NAMES[MASK_FIELD_COUNT] = { "kind", "x", "y", "width", "height", "value", "depth test", "blit", "values" };

struct KeyMask
{
	std::uint64_t Fields[MASK_FIELD_COUNT];

	bool operator==(KeyMask const &) const = default;
};


// What an object drew in the pass before, with the key it had then: its own bytes and the values Outside_Of gathers.
struct KeyRecord
{
	std::vector<unsigned char> Bytes;
	std::uint64_t Outside = 0;
	Point2D Place;
	bool Visible = false;
	int Pass = 0;
	// The game frame of that pass, Placing_Of then, and the draw itself while GpuKeptDraws keeps it.
	int GameFrame = -1;
	std::uint64_t Placing = 0;
	GpuKeptDraw Kept;
	std::vector<KeyBlit> Blits;
	std::vector<KeyMask> Masks;
	// False when the pass stopped listing its emissive writes, so Masks does not hold all of the draw's.
	bool MasksListed = false;
	// The draws the pass could not record.
	int Unsupported = 0;
};

// The objects of one kind and part, by what changed since the pass before.
struct KeyCount
{
	long long Objects = 0;
	long long Blits = 0;
	// No draw in the pass before.
	long long New = 0;
	// Key and place the same; Differing are those whose blits changed all the same, which a key must never allow.
	long long Clean = 0;
	long long CleanBlits = 0;
	long long Differing = 0;
	// Key the same at another place; SameSource are those that drew the same pictures there.
	long long Moved = 0;
	long long MovedSameSource = 0;
	// Key changed; SameBlits are those that drew the same blits all the same, which the key gave away.
	long long Dirty = 0;
	long long DirtySameBlits = 0;
	// The objects that recorded a blit, and those of them whose blits and place equal the pass before, whatever the key says.
	long long Drawn = 0;
	long long DrawnSame = 0;
	long long DrawnClean = 0;
	// For the objects whose key changed while their blits did not: how often each byte of the object differed.
	std::map<int, long long> ChangedBytes;
	long long OutsideChanged = 0;
};

bool Enabled = false;
int Pass = 1;
int Passes = 0;
// The game frame of the pass and how many passes it has had; and the count of the game frame before.
int PassFrame = -1;
int FramePasses = 0;
int FramePassesBefore = 0;
// Changes when a setting does.
std::uint64_t Settings = 0;
// What every draw of the pass reads that can change between two passes of one game frame (View_Of).
std::uint64_t PassView = 0;
int DifferencesLogged = 0;
std::unordered_map<std::uint64_t, KeyRecord> Records;
std::map<int, KeyCount> Counts;
// The kinds of object a DRAW_KEY DIFFERENCE line was logged for, so each is logged once.
std::map<std::string, int> DifferingTypes;

// The draw that DrawKey_Begin_Object opened.
struct
{
	ObjectClass const * Object = NULL;
	DrawKeyPart Part = DRAW_KEY_BODY;
	std::uint64_t Outside = 0;
	std::uint64_t Placing = 0;
	Point2D Place;
	bool Visible = false;
	KeyRecord * Record = NULL;
} Open;


bool Environment_Asks(void)
{
	static bool const asked = [] {
		char const * const value = std::getenv("OPENYR_DRAWKEY_CHECK");
		return(value != NULL && value[0] == '1');
	}();
	return(asked);
}


std::size_t Size_Of(ObjectClass const & object)
{
	std::size_t const size = Skipped_Holder_Size(&object);
	if (size != 0) {
		return(size);
	}
	switch (object.RTTI) {
		case RTTI_VOXELANIM: return(sizeof(VoxelAnimClass));
		case RTTI_WAVE: return(sizeof(WaveClass));
		default: return(sizeof(ObjectClass));
	}
}


template <typename T>
std::uint64_t Add(std::uint64_t hash, T const & value)
{
	return(Fnv64_Add_Bytes(hash, &value, sizeof(value)));
}


// A run of an object's bytes that its key leaves out.
struct ByteRange
{
	std::size_t First;
	std::size_t Size;
};


template <typename T>
ByteRange Range_Of(ObjectClass const & object, T const & member)
{
	return(ByteRange{ (std::size_t)((unsigned char const *)&member - (unsigned char const *)&object), sizeof(member) });
}


// The bytes of the object that no draw reads, in rising order. Every other byte is part of the key, so a member
// missing here costs a needless redraw and never a stale picture. Add a member only after reading every draw of
// the class for it.
std::vector<ByteRange> const & Ignored_Of(ObjectClass const & object)
{
	static std::map<int, std::vector<ByteRange>> ranges;
	auto found = ranges.find((int)object.RTTI);
	if (found != ranges.end()) {
		return(found->second);
	}
	std::vector<ByteRange> & ignored = ranges[(int)object.RTTI];
	// Render clears it and the logic sets it; the object pass draws every object whatever it holds.
	ignored.push_back(Range_Of(object, object.IsToDisplay));
	// The render scene's notes on the object (renderscene.h).
	ignored.push_back(Range_Of(object, object.RenderItem));
	ignored.push_back(Range_Of(object, object.IsRenderChanged));
	if (object.Is_Techno()) {
		// Counters and delays of the mission and weapon logic (MissionClass::AI, TechnoClass::AI, TechnoClass::Rearm_Delay
		// and the target scans), which no draw reads.
		TechnoClass const & techno = static_cast<TechnoClass const &>(object);
		ignored.push_back(Range_Of(object, techno.MissionAccumulateTime));
		ignored.push_back(Range_Of(object, techno.MissionStartFrame));
		ignored.push_back(Range_Of(object, techno.TargetingTimer));
		ignored.push_back(Range_Of(object, techno.WeaponsDisabledFrames));
		ignored.push_back(Range_Of(object, techno.BurstResetTimer));
	}
	if (object.Is_Foot()) {
		// The waits of the path search (FootClass::Basic_Path and the locomotors).
		FootClass const & foot = static_cast<FootClass const &>(object);
		ignored.push_back(Range_Of(object, foot.PathDelay));
		ignored.push_back(Range_Of(object, foot.BlockagePathDelay));
	}
	std::sort(ignored.begin(), ignored.end(), [](ByteRange const & a, ByteRange const & b) { return(a.First < b.First); });
	return(ignored);
}


// The key compares the raw bytes of an object, and among them the unused part of an inline std::string buffer, which
// the address sanitizer marks as unreadable. Only the sanitizer's build reads these bytes one by one, past its check.
#ifdef __SANITIZE_ADDRESS__
__declspec(no_sanitize_address) bool Same_Raw(unsigned char const * a, unsigned char const * b, std::size_t size)
{
	for (std::size_t i = 0; i < size; i++) {
		if (a[i] != b[i]) {
			return(false);
		}
	}
	return(true);
}


__declspec(no_sanitize_address) void Copy_Raw(unsigned char const * from, std::size_t size, std::vector<unsigned char> & to)
{
	to.resize(size);
	for (std::size_t i = 0; i < size; i++) {
		to[i] = from[i];
	}
}
#else
bool Same_Raw(unsigned char const * a, unsigned char const * b, std::size_t size)
{
	return(std::memcmp(a, b, size) == 0);
}


void Copy_Raw(unsigned char const * from, std::size_t size, std::vector<unsigned char> & to)
{
	to.assign(from, from + size);
}
#endif


// Whether the object's bytes outside the ignored ranges equal the copy.
bool Same_Bytes(ObjectClass const & object, std::vector<unsigned char> const & copy)
{
	std::size_t const size = Size_Of(object);
	if (copy.size() != size) {
		return(false);
	}
	unsigned char const * const bytes = (unsigned char const *)&object;
	std::size_t at = 0;
	for (ByteRange const & range : Ignored_Of(object)) {
		if (!Same_Raw(bytes + at, copy.data() + at, range.First - at)) {
			return(false);
		}
		at = range.First + range.Size;
	}
	return(Same_Raw(bytes + at, copy.data() + at, size - at));
}


// A draw that reads the game frame or a running timer takes the frame into its key, so the key holds only between
// two draws of one game frame.
std::uint64_t Add_Frame(std::uint64_t hash)
{
	return(Add(hash, Frame));
}


// The facings count down by the game frame, so a turn changes them while the object's bytes stand still.
std::uint64_t Add_Facing(std::uint64_t hash, FacingClass const & facing)
{
	return(Add(hash, facing.Current().As_Int()));
}


std::uint64_t Add_Locomotor(std::uint64_t hash, FootClass const & foot)
{
	ILocomotion * const locomotor = foot.Locomotion.get();
	if (locomotor == NULL) {
		return(hash);
	}
	hash = Add(hash, locomotor->Draw_Matrix(NULL));
	hash = Add(hash, locomotor->Shadow_Matrix(NULL));
	hash = Add(hash, locomotor->Draw_Point());
	hash = Add(hash, locomotor->Shadow_Point());
	return(Add(hash, locomotor->Is_Moving_Now()));
}


std::uint64_t Add_Unit(std::uint64_t hash, UnitClass const & unit)
{
	for (std::vector<TechnoRecoilState> const * const parts : {&unit.ExtraTurretRecoil, &unit.ExtraBarrelRecoil}) {
		for (TechnoRecoilState const & part : *parts) {
			hash = Add(hash, part.TravelSoFar);
		}
	}
	if (unit.MirageType != NULL && PlayerPtr != NULL) {
		hash = Add(hash, unit.Is_Shown_As_Terrain_To(View_House()));
		hash = Add(hash, unit.Mirage_Shimmer_Flags());
	}
	// The gather sparkles, a carried flag and the targeting laser are drawn by the game frame.
	if (unit.IsHarvesting || unit.Flagged != HOUSE_NONE || unit.TargetingLaserTimer != 0) {
		hash = Add_Frame(hash);
	}
	return(hash);
}


std::uint64_t Add_Building(std::uint64_t hash, BuildingClass const & building)
{
	// The repair wrench blinks by the game frame.
	if (building.Is_Wrench_Shown_To(PlayerPtr)) {
		hash = Add_Frame(hash);
	}
	return(hash);
}


std::uint64_t Add_Techno(std::uint64_t hash, TechnoClass const & techno)
{
	hash = Add_Facing(hash, techno.PrimaryFacing);
	hash = Add_Facing(hash, techno.SecondaryFacing);
	hash = Add_Facing(hash, techno.BarrelPitch);
	hash = Add(hash, (int)techno.Visual_Character());
	hash = Add(hash, techno.Get_Z_Adjust());
	hash = Add(hash, Map.HoverObject == &techno);
	if (TechnoClass::TalkBubbleOwner == &techno) {
		hash = Add(hash, (int)TechnoClass::TalkBubbleType);
		hash = Add(hash, (int)TechnoClass::TalkBubbleTimer > 0);
	}
	if (techno.House != NULL) {
		hash = Add(hash, techno.House->Is_Ally(PlayerPtr));
		hash = Add(hash, techno.Pips_Visible_To_Player());
	}
	if (techno.DisguiseType != NULL) {
		hash = Add(hash, techno.Is_Shown_In_Disguise());
		hash = Add(hash, techno.Disguise_Shimmer_Flags());
	}
	// The bomb icon counts down by the game frame.
	if (techno.Is_Bomb_Visible()) {
		hash = Add_Frame(hash);
	}
	if (techno.Is_Foot()) {
		hash = Add_Locomotor(hash, static_cast<FootClass const &>(techno));
	}
	if (techno.RTTI == RTTI_UNIT) {
		hash = Add_Unit(hash, static_cast<UnitClass const &>(techno));
	}
	if (techno.RTTI == RTTI_BUILDING) {
		hash = Add_Building(hash, static_cast<BuildingClass const &>(techno));
	}
	return(hash);
}


std::uint64_t Add_Anim(std::uint64_t hash, AnimClass const & anim)
{
	// Detailed animations are left out while the frame rate is low.
	hash = Add(hash, LastFramesPerSecond >= Detail_Min_Frame_Rate());
	if (anim.IsBuildingAnim) {
		BuildingClass const * const building = Map[anim.Render_Coord().As_Cell()].Cell_Building();
		int tint[3] = { 0, 0, 0 };
		hash = Add(hash, building != NULL && building->Effect_Tint(tint[0], tint[1], tint[2]));
		hash = Add(hash, tint);
	}
	// An effect on a building is drawn in front of the building's body.
	hash = Add(hash, anim.Draw_ZAdjust());
	return(hash);
}


// What the object's draws read outside the object itself.
std::uint64_t Outside_Of(ObjectClass const & object, DrawKeyPart part)
{
	std::uint64_t hash = FNV64_BASIS;
	// An attached animation takes its place and height from its owner.
	Coord const coord = object.Render_Coord();
	hash = Add(hash, coord);
	hash = Add(hash, object.Get_Height());
	hash = Add(hash, Map.Is_Shrouded(coord));
	hash = Add(hash, Map.Is_Fogged(coord));
	hash = Add(hash, PlayerPtr);
	hash = Add(hash, View_House());
	hash = Add(hash, View_Sees_All());
	hash = Add(hash, (bool)Debug_Map);
	hash = Add(hash, Options.DetailLevel);
	hash = Add(hash, IonStormClass::Level_Light());
	if (object.Is_Techno()) {
		hash = Add_Techno(hash, static_cast<TechnoClass const &>(object));
	}
	if (object.RTTI == RTTI_ANIM) {
		hash = Add_Anim(hash, static_cast<AnimClass const &>(object));
	}
	if (object.RTTI == RTTI_PARTICLE) {
		hash = Add(hash, static_cast<ParticleClass const &>(object).Draw_Depth());
	}
	// The light of the cell the object stands on and of the cell it takes its brightness from.
	CellClass const * const cells[2] = { &Map[(Coord const &)object.PositionCoord], &Map[object.Get_Target_Cell()] };
	for (CellClass const * cell : cells) {
		hash = Add(hash, cell->Brightness);
		hash = Add(hash, cell->TileBrightness);
		hash = Add(hash, cell->AltBrightness);
		hash = Add(hash, cell->RedTint);
		hash = Add(hash, cell->GreenTint);
		hash = Add(hash, cell->BlueTint);
		hash = Add(hash, cell->Drawer);
		hash = Add(hash, (bool)cell->IsOvershadowed);
	}
	hash = Add(hash, Kept_Table_Generation());
	hash = Add(hash, TacticalRect);
	// The view: a draw depends on its origin and zoom beyond the object's own pixel, as the click list entries do.
	hash = Add(hash, TacticalMap->TacPixelX);
	hash = Add(hash, TacticalMap->TacPixelY);
	hash = Add(hash, TacticalMap->ZoomFactor);
	hash = Add(hash, Settings);
	if (Options.GpuVoxelSubpixel && object.Is_Foot()) {
		float shift[2] = { 0.0f, 0.0f };
		object.Render_Sub_Offset(shift[0], shift[1]);
		hash = Add(hash, shift);
	}
	return(Add(hash, (int)part));
}


std::uint64_t Mix(std::uint64_t hash, std::uint64_t value)
{
	return((hash ^ value) * 0x9E3779B97F4A7C15ull);
}


std::uint64_t Pass_View(void)
{
	std::uint64_t hash = Fnv64_Add_Bytes(FNV64_BASIS, &TacticalRect, sizeof(TacticalRect));
	hash = Add(hash, TacticalMap->ZoomFactor);
	hash = Add(hash, Settings);
	hash = Add(hash, Kept_Table_Generation());
	hash = Add(hash, PlayerPtr);
	hash = Add(hash, View_House());
	hash = Add(hash, View_Sees_All());
	hash = Add(hash, (bool)Debug_Map);
	hash = Add(hash, LastFramesPerSecond >= Detail_Min_Frame_Rate());
	return(hash);
}


// What the object's draws read that can change between two passes of one game frame, during which the game's own
// state stands still, apart from where the object is drawn: the size and zoom of the view, the settings, the drawing
// tables, the pointer and the clocks that do not count game frames.
std::uint64_t View_Of(ObjectClass const & object, DrawKeyPart part)
{
	std::uint64_t hash = Mix(PassView, (std::uint64_t)part);
	if (object.Is_Techno()) {
		// A turn in progress is drawn part way back toward the game frame before, by the time since that frame.
		TechnoClass const & techno = static_cast<TechnoClass const &>(object);
		hash = Mix(hash, (std::uint64_t)techno.PrimaryFacing.Current().As_Int());
		hash = Mix(hash, (std::uint64_t)techno.SecondaryFacing.Current().As_Int());
		hash = Mix(hash, (std::uint64_t)techno.BarrelPitch.Current().As_Int());
		hash = Mix(hash, Map.HoverObject == &object);
		if (TechnoClass::TalkBubbleOwner == &object) {
			hash = Mix(hash, (std::uint64_t)TechnoClass::TalkBubbleType * 2 + ((int)TechnoClass::TalkBubbleTimer > 0));
		}
	}
	return(hash);
}


// Where the object is drawn beyond its whole pixel: the view's origin, which the depth and the click list entries
// take, and for a vehicle the part of a pixel its voxels are moved by.
std::uint64_t Placing_Of(ObjectClass const & object)
{
	std::uint64_t hash = Mix((std::uint64_t)(unsigned)TacticalMap->TacPixelX, (std::uint64_t)(unsigned)TacticalMap->TacPixelY);
	// A draw of the whole view starts the depth buffer's scroll offset again, and a kept draw holds depths counted from it.
	hash = Mix(hash, DepthBuffer != NULL ? DepthBuffer->Get_Scroll() : 0);
	if (Options.GpuVoxelSubpixel && object.RTTI == RTTI_UNIT) {
		float shift[2] = { 0.0f, 0.0f };
		object.Render_Sub_Offset(shift[0], shift[1]);
		std::uint64_t bits = 0;
		std::memcpy(&bits, shift, sizeof(bits));
		hash = Mix(hash, bits);
	}
	return(hash);
}


// Counts the bytes in which the object differs from the copy, outside the ignored ranges.
#ifdef __SANITIZE_ADDRESS__
__declspec(no_sanitize_address)
#endif
void Count_Changed_Bytes(ObjectClass const & object, std::vector<unsigned char> const & copy, KeyCount & count)
{
	if (copy.size() != Size_Of(object)) {
		return;
	}
	unsigned char const * const bytes = (unsigned char const *)&object;
	std::vector<ByteRange> const & ignored = Ignored_Of(object);
	std::size_t next = 0;
	for (std::size_t i = 0; i < copy.size(); i++) {
		while (next < ignored.size() && i >= ignored[next].First + ignored[next].Size) {
			next++;
		}
		if (next < ignored.size() && i >= ignored[next].First) {
			continue;
		}
		if (bytes[i] != copy[i]) {
			count.ChangedBytes[(int)i]++;
		}
	}
}


std::uint64_t Bytes_Hash(void const * data, std::size_t length)
{
	return(Fnv64_Add_Bytes(FNV64_BASIS, data, length));
}


// The lighting rows the object's layers read. The rows past the entries of the layers' normal table are whatever
// the object prepared before left there.
std::uint64_t Add_Lighting(std::uint64_t hash, GpuVoxelPrepared const & prepared)
{
	if (prepared.Scene.Objects.empty()) {
		return(hash);
	}
	VoxelRenderStruct const & first = prepared.Scene.Objects.front();
	int const normal_type = first.VoxLib->Get_Layer_Info(first.Layer, first.Info).NormalType;
	std::size_t const count = normal_type >= 1 && normal_type <= 4 ? (std::size_t)VoxelNormalTableEntryCount[normal_type] : sizeof(prepared.Lighting);
	return(Fnv64_Add_Bytes(hash, prepared.Lighting, std::min(count, sizeof(prepared.Lighting))));
}


// The layers of a prepared voxel object by what they hold: an object that nothing keeps is prepared anew every pass.
std::uint64_t Add_Layers(std::uint64_t hash, GpuVoxelPrepared const & prepared)
{
	for (VoxelShadowRenderStruct const & shadow : prepared.Scene.Shadows) {
		hash = Add(hash, shadow.VoxLib);
		hash = Add(hash, shadow.Layer);
		hash = Add(hash, shadow.Info);
		hash = Add(hash, shadow.ShadowCorner);
	}
	for (VoxelRenderStruct const & object : prepared.Scene.Objects) {
		hash = Add(hash, object.VoxLib);
		hash = Add(hash, object.Layer);
		hash = Add(hash, object.Info);
		hash = Add(hash, object.AnchorCornerIndex);
		hash = Add(hash, object.MinBounds);
		hash = Add(hash, object.MaxBounds);
		hash = Add(hash, object.BoxCorner);
	}
	return(hash);
}


KeyBlit Blit_Of(GpuDrawList const & list, GpuBlit const & blit)
{
	KeyBlit key = {};
	std::uint64_t * const f = key.Fields;
	f[KEY_KIND] = (std::uint64_t)blit.Desc.Kind;
	f[KEY_ZREAD] = blit.Desc.ZRead;
	f[KEY_TRANSLATOR] = (std::uint64_t)(std::uintptr_t)blit.Desc.Translator;
	f[KEY_ALPHA_REMAP] = (std::uint64_t)(std::uintptr_t)blit.Desc.AlphaRemap;
	f[KEY_MASK] = blit.Desc.Mask;
	f[KEY_WIDTH] = (std::uint64_t)blit.Width;
	f[KEY_HEIGHT] = (std::uint64_t)blit.Height;
	f[KEY_ALPHA_LEVEL] = (std::uint64_t)blit.AlphaLevel;
	f[KEY_COLOUR] = (std::uint64_t)blit.Colour;
	f[KEY_BRIGHTEN] = (std::uint64_t)blit.Brighten;
	f[KEY_LINE] = (std::uint64_t)blit.Line;
	f[KEY_LINE_KIND] = (std::uint64_t)blit.LineKind;
	f[KEY_FADE] = (std::uint64_t)blit.Fade;
	f[KEY_FLAGS] = (std::uint64_t)((blit.NoPixels ? 1 : 0) | (blit.Cloaked ? 2 : 0) | (blit.Slant > 0 ? 4 : 0) | (blit.Slant < 0 ? 8 : 0));
	f[KEY_PREDATOR] = (std::uint64_t)blit.Predator;
	f[KEY_Z_NUMERATOR] = (std::uint64_t)blit.ZNumerator;
	f[KEY_Z_DENOMINATOR] = (std::uint64_t)blit.ZDenominator;
	f[KEY_Z_WRAP] = Add(Add(Add(FNV64_BASIS, blit.ZWrap), blit.ZColumn), blit.ZRow);
	if (blit.Line >= GPU_WAVE_CUSTOM) {
		f[KEY_TINT] = Add(FNV64_BASIS, blit.Tint);
	}
	std::size_t const size = (std::size_t)blit.Width * blit.Height;
	std::uint64_t picture = FNV64_BASIS;
	if (blit.InAtlas) {
		// The picture itself and not its place in the atlas, which changes when the atlas is emptied.
		std::vector<unsigned char> const & atlas = GpuDraw_Atlas().Bytes;
		for (int row = 0; row < blit.Height && blit.Pixels + (std::size_t)row * blit.Pitch + blit.Width <= atlas.size(); row++) {
			picture = Fnv64_Add_Bytes(picture, &atlas[blit.Pixels + (std::size_t)row * blit.Pitch], (std::size_t)blit.Width);
		}
	} else if (!blit.NoPixels && blit.Colour < 0 && blit.Pixels + size <= list.PixelArena.size()) {
		picture = Fnv64_Add_Bytes(picture, &list.PixelArena[blit.Pixels], size);
	}
	f[KEY_PICTURE] = picture;
	if (blit.ZShape >= 0 && blit.ZShape + size <= list.ZShapeArena.size()) {
		f[KEY_Z_SHAPE] = Bytes_Hash(&list.ZShapeArena[blit.ZShape], size);
	}
	if (blit.Voxel >= 0 && blit.Voxel < (int)list.Voxels.size()) {
		GpuVoxelPart const & part = list.Voxels[blit.Voxel];
		f[KEY_VOXEL_AREA] = Add(Add(FNV64_BASIS, part.Area), part.Scratch);
		f[KEY_VOXEL_SHIFT] = Add(Add(FNV64_BASIS, part.ShiftX), part.ShiftY);
		f[KEY_VOXEL_OFFSET] = Add(Add(FNV64_BASIS, blit.VoxelX), blit.VoxelY);
		std::uint64_t lighting = FNV64_BASIS;
		std::uint64_t pieces = FNV64_BASIS;
		std::uint64_t dests = FNV64_BASIS;
		for (GpuVoxelPiece const & piece : part.Pieces) {
			dests = Add(dests, piece.Dest);
			if (piece.Prepared) {
				lighting = Add_Lighting(lighting, *piece.Prepared);
				pieces = Add_Layers(pieces, *piece.Prepared);
				dests = Add(dests, piece.Prepared->Scene.Center);
				dests = Add(dests, piece.Prepared->Scene.Region.Point);
				dests = Add(dests, piece.Prepared->Scene.Region.Bounds);
			}
		}
		f[KEY_VOXEL_LIGHTING] = lighting;
		f[KEY_VOXEL_PIECES] = pieces;
		f[KEY_VOXEL_DEST] = dests;
	}
	f[KEY_X] = (std::uint64_t)blit.X;
	f[KEY_Y] = (std::uint64_t)blit.Y;
	f[KEY_Z_FIRST] = (std::uint64_t)blit.ZFirst;
	f[KEY_Z_FRACTION] = (std::uint64_t)blit.ZFraction;
	return(key);
}


// The write with its blit counted from first_blit.
KeyMask Mask_Of(GpuDrawList const & list, GpuMaskOp const & op, int first_blit)
{
	KeyMask mask = {};
	mask.Fields[MASK_KIND] = (std::uint64_t)op.Kind;
	mask.Fields[MASK_X] = (std::uint64_t)op.X;
	mask.Fields[MASK_Y] = (std::uint64_t)op.Y;
	mask.Fields[MASK_WIDTH] = (std::uint64_t)op.Width;
	mask.Fields[MASK_HEIGHT] = (std::uint64_t)op.Height;
	mask.Fields[MASK_VALUE] = op.Value;
	mask.Fields[MASK_DEPTH] = op.Depth;
	mask.Fields[MASK_BLIT] = (std::uint64_t)(op.Blit < 0 ? -1 : op.Blit - first_blit);
	std::size_t const size = (std::size_t)op.Width * op.Height;
	if (Mask_Has_Values(op.Kind) && op.Values + size <= list.MaskValues.size()) {
		mask.Fields[MASK_VALUES] = Bytes_Hash(&list.MaskValues[op.Values], size);
	}
	return(mask);
}


// The first value in which two blits differ, or KEY_FIELD_COUNT; without the place values, only what is drawn counts.
int First_Difference(KeyBlit const & a, KeyBlit const & b, bool with_place)
{
	int const count = with_place ? KEY_FIELD_COUNT : KEY_PLACE_FIRST;
	for (int i = 0; i < count; i++) {
		if (a.Fields[i] != b.Fields[i]) {
			return(i);
		}
	}
	return(KEY_FIELD_COUNT);
}


bool Same(std::vector<KeyBlit> const & a, std::vector<KeyBlit> const & b, bool with_place)
{
	if (a.size() != b.size()) {
		return(false);
	}
	for (std::size_t i = 0; i < a.size(); i++) {
		if (First_Difference(a[i], b[i], with_place) != KEY_FIELD_COUNT) {
			return(false);
		}
	}
	return(true);
}


char const * Part_Name(int part)
{
	static char const * const NAMES[DRAW_KEY_PART_COUNT] = { "body", "post", "overlays" };
	return(NAMES[part]);
}


void Log_Difference(ObjectClass const & object, DrawKeyPart part, KeyRecord const & record, std::vector<KeyBlit> const & blits, std::vector<KeyMask> const & masks, int unsupported)
{
	ObjectTypeClass const * const type = object.Class_Of();
	std::string const name = std::string(Name_From_RTTI(object.RTTI)) + " " + (type != NULL ? type->Name() : "?") + " " + Part_Name(part);
	if (DifferingTypes[name]++ > 0 || DifferencesLogged >= 40) {
		return;
	}
	DifferencesLogged++;
	std::size_t first = 0;
	while (first < blits.size() && first < record.Blits.size() && First_Difference(blits[first], record.Blits[first], true) == KEY_FIELD_COUNT) {
		first++;
	}
	if (first < blits.size() && first < record.Blits.size()) {
		int const field = First_Difference(blits[first], record.Blits[first], true);
		DebugString("DRAW_KEY DIFFERENCE %s: key and place unchanged, blits %d, blit %d differs in %s: %llx then, %llx now\n", name.c_str(), (int)blits.size(), (int)first,
			KEY_FIELD_NAMES[field], (unsigned long long)record.Blits[first].Fields[field], (unsigned long long)blits[first].Fields[field]);
	} else if (first < blits.size() || first < record.Blits.size()) {
		DebugString("DRAW_KEY DIFFERENCE %s: key and place unchanged, blits %d then %d now\n", name.c_str(), (int)record.Blits.size(), (int)blits.size());
	} else if (masks.size() != record.Masks.size()) {
		DebugString("DRAW_KEY DIFFERENCE %s: key and place unchanged, blits %d the same, emissive writes %d then %d now\n", name.c_str(), (int)blits.size(), (int)record.Masks.size(), (int)masks.size());
	} else if (masks != record.Masks) {
		std::size_t op = 0;
		while (masks[op] == record.Masks[op]) {
			op++;
		}
		int field = 0;
		while (masks[op].Fields[field] == record.Masks[op].Fields[field]) {
			field++;
		}
		DebugString("DRAW_KEY DIFFERENCE %s: key and place unchanged, blits %d the same, emissive write %d of %d differs in %s: %llx then, %llx now\n", name.c_str(), (int)blits.size(), (int)op, (int)masks.size(),
			MASK_FIELD_NAMES[field], (unsigned long long)record.Masks[op].Fields[field], (unsigned long long)masks[op].Fields[field]);
	} else {
		DebugString("DRAW_KEY DIFFERENCE %s: key and place unchanged, blits %d the same, unrecorded draws %d then %d now\n", name.c_str(), (int)blits.size(), record.Unsupported, unsupported);
	}
}


void Log_Counts(void)
{
	KeyCount total;
	for (auto const & [kind, count] : Counts) {
		DebugString("DRAW_KEY %s %s: objects %lld blits %lld new %lld clean %lld (blits %lld, differing %lld) moved %lld (same source %lld) dirty %lld (same blits %lld)\n",
			Name_From_RTTI((RTTIType)(kind / DRAW_KEY_PART_COUNT)), Part_Name(kind % DRAW_KEY_PART_COUNT), count.Objects, count.Blits, count.New, count.Clean, count.CleanBlits, count.Differing,
			count.Moved, count.MovedSameSource, count.Dirty, count.DirtySameBlits);
		if (count.DirtySameBlits > 0) {
			// The bytes that changed most often while the blits stayed, as runs of bytes with one count.
			std::string text;
			int shown = 0;
			for (auto it = count.ChangedBytes.begin(); it != count.ChangedBytes.end() && shown < 48;) {
				auto end = std::next(it);
				int last = it->first;
				while (end != count.ChangedBytes.end() && end->first == last + 1 && end->second * 4 >= it->second && end->second <= it->second * 4) {
					last = end->first;
					++end;
				}
				if (it->second * 50 >= count.DirtySameBlits) {
					char entry[64];
					std::snprintf(entry, sizeof(entry), " %d-%d:%lld", it->first, last, it->second);
					text += entry;
					shown++;
				}
				it = end;
			}
			DebugString("DRAW_KEY %s %s: of %lld redrawn with the same blits, outside values changed in %lld, bytes changed in over 2%%:%s\n",
				Name_From_RTTI((RTTIType)(kind / DRAW_KEY_PART_COUNT)), Part_Name(kind % DRAW_KEY_PART_COUNT), count.DirtySameBlits, count.OutsideChanged, text.c_str());
		}
		if (count.Drawn > 0) {
			DebugString("DRAW_KEY %s %s: with blits %lld, same as the pass before %lld, clean by key %lld\n",
				Name_From_RTTI((RTTIType)(kind / DRAW_KEY_PART_COUNT)), Part_Name(kind % DRAW_KEY_PART_COUNT), count.Drawn, count.DrawnSame, count.DrawnClean);
		}
		total.Drawn += count.Drawn;
		total.DrawnSame += count.DrawnSame;
		total.DrawnClean += count.DrawnClean;
		total.Objects += count.Objects;
		total.Blits += count.Blits;
		total.New += count.New;
		total.Clean += count.Clean;
		total.CleanBlits += count.CleanBlits;
		total.Differing += count.Differing;
		total.Moved += count.Moved;
		total.MovedSameSource += count.MovedSameSource;
		total.Dirty += count.Dirty;
		total.DirtySameBlits += count.DirtySameBlits;
	}
	DebugString("DRAW_KEY total: passes %d objects %lld blits %lld new %lld clean %lld (blits %lld, differing %lld) moved %lld (same source %lld) dirty %lld (same blits %lld), kinds differing %d\n",
		Passes, total.Objects, total.Blits, total.New, total.Clean, total.CleanBlits, total.Differing, total.Moved, total.MovedSameSource, total.Dirty, total.DirtySameBlits, (int)DifferingTypes.size());
	DebugString("DRAW_KEY drawn: objects with blits %lld, with the blits and place of the pass before %lld, clean by key %lld\n", total.Drawn, total.DrawnSame, total.DrawnClean);
}

}


bool DrawKey_Check_Is_On(void)
{
	return(Enabled || Environment_Asks());
}


void DrawKey_Set_Check(bool enabled)
{
	if (Enabled && !enabled) {
		Log_Counts();
	}
	if (Enabled != enabled) {
		Records.clear();
		Counts.clear();
		DifferingTypes.clear();
		Passes = 0;
		DifferencesLogged = 0;
	}
	Enabled = enabled;
}


std::vector<std::uint64_t> DrawKey_List_Values(GpuDrawList const & list, std::size_t first_blit, std::size_t first_write)
{
	std::vector<std::uint64_t> values;
	for (std::size_t index = first_blit; index < list.Blits.size(); index++) {
		KeyBlit const key = Blit_Of(list, list.Blits[index]);
		values.push_back(Bytes_Hash(key.Fields, sizeof(key.Fields)));
	}
	for (std::size_t index = first_write; index < list.MaskOps.size(); index++) {
		KeyMask const mask = Mask_Of(list, list.MaskOps[index], (int)first_blit);
		values.push_back(Bytes_Hash(mask.Fields, sizeof(mask.Fields)));
	}
	return(values);
}


bool DrawKey_Pass_Repeats_Frame(void)
{
	return(FramePasses > 1 || FramePassesBefore > 1);
}


void DrawKey_Next_Pass(void)
{
	Pass++;
	Open.Object = NULL;
	if (PassFrame != Frame) {
		PassFrame = Frame;
		FramePassesBefore = FramePasses;
		FramePasses = 0;
	}
	FramePasses++;
	Settings = Fnv64_Add_Bytes(FNV64_BASIS, static_cast<OptionsClass const *>(&Options), sizeof(OptionsClass));
	PassView = Pass_View();
	if (DrawKey_Check_Is_On()) {
		if (Passes == 0 && !Enabled) {
			DebugString("DRAW_KEY check on from the environment\n");
		}
		Passes++;
		// With the environment variable alone nothing turns the check off, so the counts are logged as the game goes.
		if (!Enabled && Passes % 1000 == 0) {
			Log_Counts();
		}
	}
	if (Pass % 256 == 0) {
		for (auto it = Records.begin(); it != Records.end();) {
			it = it->second.Pass < Pass - 1 ? Records.erase(it) : std::next(it);
		}
	}
}


namespace {

std::uint64_t Record_Id(ObjectClass const & object, DrawKeyPart part)
{
	return(((std::uint64_t)(unsigned)object.ID << 8) | ((std::uint64_t)object.RTTI << 2) | (std::uint64_t)part);
}

}


bool DrawKey_Begin_Object(ObjectClass const & object, DrawKeyPart part, bool keeping, GpuKeptDraw * & kept)
{
	kept = NULL;
	Open.Object = NULL;
	Open.Visible = TacticalMap->Coord_To_Pixel(object.Render_Coord(), Open.Place);
	// The body draws that are kept begin with this test and record nothing when it fails.
	if (keeping && !Open.Visible) {
		return(false);
	}
	Open.Object = &object;
	Open.Part = part;
	Open.Place += object.Render_Blend_Offset();
	Open.Record = &Records[Record_Id(object, part)];
	if (!keeping) {
		Open.Outside = Outside_Of(object, part);
		Open.Record->Kept.Usable = false;
		return(false);
	}
	Open.Outside = View_Of(object, part);
	Open.Placing = Placing_Of(object);
	KeyRecord const & record = *Open.Record;
	kept = &Open.Record->Kept;
	if (record.Pass != Pass - 1 || record.GameFrame != Frame || !record.Visible || record.Outside != Open.Outside || !Same_Bytes(object, record.Bytes)) {
		return(false);
	}
	if (record.Place != Open.Place || record.Placing != Open.Placing) {
		// The draw is the one kept but for where it lies.
		Perf_Count(PERF_COUNT_GPU_MOVED_DRAWS);
		return(false);
	}
	return(true);
}


void DrawKey_Keep_Object(void)
{
	if (Open.Object != NULL) {
		// The draw clears the flag; the logic sets it again.
		Open.Object->IsToDisplay = false;
		Open.Record->Pass = Pass;
		Open.Object = NULL;
	}
}


namespace {

void Store_Key(ObjectClass const & object, KeyRecord & record)
{
	Copy_Raw((unsigned char const *)&object, Size_Of(object), record.Bytes);
	record.Outside = Open.Outside;
	record.Placing = Open.Placing;
	record.Place = Open.Place;
	record.Visible = Open.Visible;
	record.Pass = Pass;
	record.GameFrame = Frame;
}

}


void DrawKey_End_Object(GpuDrawList const & list, DrawKeyMark const & mark, bool masks_listed)
{
	if (Open.Object == NULL) {
		return;
	}
	ObjectClass const & object = *Open.Object;
	Open.Object = NULL;
	KeyRecord & record = *Open.Record;
	if (!DrawKey_Check_Is_On()) {
		Store_Key(object, record);
		return;
	}

	static std::vector<KeyBlit> blits;
	blits.clear();
	for (std::size_t i = mark.Blits; i < list.Blits.size(); i++) {
		blits.push_back(Blit_Of(list, list.Blits[i]));
	}
	int const unsupported = list.Unsupported - mark.Unsupported;
	static std::vector<KeyMask> masks;
	masks.clear();
	masks_listed = masks_listed && mark.MasksListed;
	for (std::size_t i = mark.MaskOps; masks_listed && i < list.MaskOps.size(); i++) {
		masks.push_back(Mask_Of(list, list.MaskOps[i], (int)mark.Blits));
	}

	KeyCount & count = Counts[(int)object.RTTI * DRAW_KEY_PART_COUNT + Open.Part];
	count.Objects++;
	count.Blits += (long long)blits.size();
	bool const same_place = record.Visible == Open.Visible && record.Place == Open.Place;
	bool const known = record.Pass == Pass - 1;
	bool const same_masks = !masks_listed || !record.MasksListed || masks == record.Masks;
	bool const same_blits = known && same_place && unsupported == record.Unsupported && same_masks && Same(blits, record.Blits, true);
	bool const same_bytes = known && Same_Bytes(object, record.Bytes);
	count.Drawn += !blits.empty();
	count.DrawnSame += !blits.empty() && same_blits;
	if (!known) {
		count.New++;
	} else if (!same_bytes || record.Outside != Open.Outside) {
		count.Dirty++;
		if (same_blits) {
			count.DirtySameBlits++;
			count.OutsideChanged += record.Outside != Open.Outside;
			Count_Changed_Bytes(object, record.Bytes, count);
		}
	} else if (!same_place) {
		count.Moved++;
		count.MovedSameSource += Same(blits, record.Blits, false);
	} else {
		count.Clean++;
		count.CleanBlits += (long long)blits.size();
		count.DrawnClean += !blits.empty();
		if (!same_blits) {
			count.Differing++;
			Log_Difference(object, Open.Part, record, blits, masks, unsupported);
		}
	}
	Store_Key(object, record);
	record.Blits = blits;
	record.Masks = masks;
	record.MasksListed = masks_listed;
	record.Unsupported = unsupported;
}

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
#include "gpudraw.h"
#include "infantry.h"
#include "keptcopy.h"
#include "object.h"
#include "objtype.h"
#include "particle.h"
#include "partsys.h"
#include "tactical.h"
#include "terrain.h"
#include "unit.h"
#include "vanim.h"
#include "wave.h"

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

// One recorded blit without the places of its data in the pass's arenas, which differ from pass to pass. Source
// names what is drawn and Place where and at what depth.
struct KeyBlit
{
	std::uint64_t Source;
	std::uint64_t Place;
	// Parts of Source, to name what differs: the translator and lighting remap, and the picture.
	std::uint64_t Tables;
	std::uint64_t Picture;
};

// What an object drew in the pass before, with the key it had then: its own bytes and the values Outside_Of gathers.
struct KeyRecord
{
	std::vector<unsigned char> Bytes;
	std::uint64_t Outside = 0;
	Point2D Place;
	bool Visible = false;
	int Pass = 0;
	std::vector<KeyBlit> Blits;
	std::uint64_t Masks = 0;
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
	Point2D Place;
	bool Visible = false;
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
	switch (object.RTTI) {
		case RTTI_UNIT: return(sizeof(UnitClass));
		case RTTI_INFANTRY: return(sizeof(InfantryClass));
		case RTTI_AIRCRAFT: return(sizeof(AircraftClass));
		case RTTI_BUILDING: return(sizeof(BuildingClass));
		case RTTI_TERRAIN: return(sizeof(TerrainClass));
		case RTTI_PARTICLE: return(sizeof(ParticleClass));
		case RTTI_PARTICLESYSTEM: return(sizeof(ParticleSystemClass));
		case RTTI_BULLET: return(sizeof(BulletClass));
		case RTTI_ANIM: return(sizeof(AnimClass));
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
		if (std::memcmp(bytes + at, copy.data() + at, range.First - at) != 0) {
			return(false);
		}
		at = range.First + range.Size;
	}
	return(std::memcmp(bytes + at, copy.data() + at, size - at) == 0);
}


// What the object's draws read outside the object itself.
std::uint64_t Outside_Of(ObjectClass const & object, DrawKeyPart part)
{
	std::uint64_t hash = FNV64_BASIS;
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
	return(Add(hash, (int)part));
}


// Counts the bytes in which the object differs from the copy, outside the ignored ranges.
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


KeyBlit Blit_Of(GpuDrawList const & list, GpuBlit const & blit)
{
	std::uint64_t source = FNV64_BASIS;
	source = Add(source, (int)blit.Desc.Kind);
	source = Add(source, blit.Desc.ZRead);
	source = Add(source, blit.Desc.Translator);
	source = Add(source, blit.Desc.AlphaRemap);
	source = Add(source, blit.Desc.Mask);
	std::uint64_t const tables = source;
	source = Add(source, blit.Width);
	source = Add(source, blit.Height);
	source = Add(source, blit.AlphaLevel);
	source = Add(source, blit.Colour);
	source = Add(source, blit.Brighten);
	source = Add(source, blit.Line);
	source = Add(source, (int)blit.LineKind);
	source = Add(source, blit.Fade);
	source = Add(source, blit.NoPixels);
	source = Add(source, blit.Cloaked);
	source = Add(source, blit.Predator);
	source = Add(source, blit.ZNumerator);
	source = Add(source, blit.ZDenominator);
	source = Add(source, blit.ZWrap);
	if (blit.Line >= GPU_WAVE_CUSTOM) {
		source = Add(source, blit.Tint);
	}
	std::size_t const size = (std::size_t)blit.Width * blit.Height;
	std::uint64_t const before_picture = source;
	if (blit.InAtlas) {
		// The picture itself and not its place in the atlas, which changes when the atlas is emptied.
		std::vector<unsigned char> const & atlas = GpuDraw_Atlas().Bytes;
		for (int row = 0; row < blit.Height && blit.Pixels + (std::size_t)row * blit.Pitch + blit.Width <= atlas.size(); row++) {
			source = Fnv64_Add_Bytes(source, &atlas[blit.Pixels + (std::size_t)row * blit.Pitch], (std::size_t)blit.Width);
		}
	} else if (!blit.NoPixels && blit.Colour < 0 && blit.Pixels + size <= list.PixelArena.size()) {
		source = Fnv64_Add_Bytes(source, &list.PixelArena[blit.Pixels], size);
	}
	std::uint64_t const picture = source ^ before_picture;
	if (blit.ZShape >= 0 && blit.ZShape + size <= list.ZShapeArena.size()) {
		source = Add(source, Bytes_Hash(&list.ZShapeArena[blit.ZShape], size));
	}
	if (blit.Voxel >= 0 && blit.Voxel < (int)list.Voxels.size()) {
		GpuVoxelPart const & part = list.Voxels[blit.Voxel];
		source = Add(source, part.Area);
		source = Add(source, part.Scratch);
		source = Add(source, part.ShiftX);
		source = Add(source, part.ShiftY);
		source = Add(source, blit.VoxelX);
		source = Add(source, blit.VoxelY);
		for (GpuVoxelPiece const & piece : part.Pieces) {
			source = Add(source, piece.Prepared.get());
			source = Add(source, piece.Dest);
		}
	}
	std::uint64_t place = FNV64_BASIS;
	place = Add(place, blit.X);
	place = Add(place, blit.Y);
	place = Add(place, blit.ZFirst);
	place = Add(place, blit.ZFraction);
	return(KeyBlit{ source, place, tables, picture });
}


bool Same(std::vector<KeyBlit> const & a, std::vector<KeyBlit> const & b, bool with_place)
{
	if (a.size() != b.size()) {
		return(false);
	}
	for (std::size_t i = 0; i < a.size(); i++) {
		if (a[i].Source != b[i].Source || (with_place && a[i].Place != b[i].Place)) {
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


void Log_Difference(ObjectClass const & object, DrawKeyPart part, KeyRecord const & record, std::vector<KeyBlit> const & blits)
{
	ObjectTypeClass const * const type = object.Class_Of();
	std::string const name = std::string(Name_From_RTTI(object.RTTI)) + " " + (type != NULL ? type->Name() : "?") + " " + Part_Name(part);
	if (DifferingTypes[name]++ > 0 || DifferencesLogged >= 40) {
		return;
	}
	DifferencesLogged++;
	std::size_t first = 0;
	while (first < blits.size() && first < record.Blits.size() && blits[first].Source == record.Blits[first].Source && blits[first].Place == record.Blits[first].Place) {
		first++;
	}
	bool const both = first < blits.size() && first < record.Blits.size();
	bool const source = both && blits[first].Source != record.Blits[first].Source;
	char const * what = "place";
	if (!both) {
		what = "count";
	} else if (blits[first].Tables != record.Blits[first].Tables) {
		what = "translator or lighting remap";
	} else if (blits[first].Picture != record.Blits[first].Picture) {
		what = "picture";
	} else if (source) {
		what = "other source value";
	}
	DebugString("DRAW_KEY DIFFERENCE %s: key and place unchanged, blits %d then %d now, first differing blit %d (%s)\n", name.c_str(), (int)record.Blits.size(), (int)blits.size(), (int)first,
		what);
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


void DrawKey_Next_Pass(void)
{
	if (!DrawKey_Check_Is_On()) {
		return;
	}
	Pass++;
	Passes++;
	Open.Object = NULL;
	// With the environment variable alone nothing turns the check off, so the counts are logged as the game goes.
	if (!Enabled && Passes % 1000 == 0) {
		Log_Counts();
	}
	if (Pass % 256 == 0) {
		for (auto it = Records.begin(); it != Records.end();) {
			it = it->second.Pass < Pass - 1 ? Records.erase(it) : std::next(it);
		}
	}
}


void DrawKey_Begin_Object(ObjectClass const & object, DrawKeyPart part)
{
	Open.Object = &object;
	Open.Part = part;
	Open.Outside = Outside_Of(object, part);
	Open.Visible = TacticalMap->Coord_To_Pixel(object.Render_Coord(), Open.Place);
	Open.Place += object.Render_Blend_Offset();
}


void DrawKey_End_Object(GpuDrawList const & list, DrawKeyMark const & mark)
{
	if (Open.Object == NULL) {
		return;
	}
	ObjectClass const & object = *Open.Object;
	Open.Object = NULL;

	static std::vector<KeyBlit> blits;
	blits.clear();
	for (std::size_t i = mark.Blits; i < list.Blits.size(); i++) {
		blits.push_back(Blit_Of(list, list.Blits[i]));
	}
	std::uint64_t masks = Add(FNV64_BASIS, list.Unsupported - mark.Unsupported);
	for (std::size_t i = mark.MaskOps; i < list.MaskOps.size(); i++) {
		GpuMaskOp const & op = list.MaskOps[i];
		masks = Add(masks, (int)op.Kind);
		masks = Add(masks, op.X);
		masks = Add(masks, op.Y);
		masks = Add(masks, op.Width);
		masks = Add(masks, op.Height);
		masks = Add(masks, op.Value);
		masks = Add(masks, op.Depth);
		masks = Add(masks, op.Blit < 0 ? -1 : op.Blit - (int)mark.Blits);
	}

	KeyCount & count = Counts[(int)object.RTTI * DRAW_KEY_PART_COUNT + Open.Part];
	count.Objects++;
	count.Blits += (long long)blits.size();
	KeyRecord & record = Records[((std::uint64_t)(unsigned)object.ID << 8) | ((std::uint64_t)object.RTTI << 2) | (std::uint64_t)Open.Part];
	bool const same_place = record.Visible == Open.Visible && record.Place == Open.Place;
	bool const known = record.Pass == Pass - 1;
	bool const same_blits = known && same_place && masks == record.Masks && Same(blits, record.Blits, true);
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
			Log_Difference(object, Open.Part, record, blits);
		}
	}
	record.Bytes.assign((unsigned char const *)&object, (unsigned char const *)&object + Size_Of(object));
	record.Outside = Open.Outside;
	record.Place = Open.Place;
	record.Visible = Open.Visible;
	record.Pass = Pass;
	record.Blits = blits;
	record.Masks = masks;
}

/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins the INI checker with a small inline catalog: which values it accepts for each form,
// which sections it checks, and what it reports.

#include "inicheck.h"

#include <cstdio>
#include <sstream>
#include <string>

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-76s %s\n", what, condition ? "ok" : "FAILED");

	if (!condition) {
		Failures++;
	}
}


char const CATALOG[] =
	"# test catalog\n"
	"Speed\trules.ini\t*\tAircraftType,BuildingType,InfantryType,UnitType\tinteger\n"
	"Speed\trules.ini\t*\tWeaponType\tspeed\n"
	"Crusher\trules.ini\t*\tUnitType\tboolean\n"
	"Primary\trules.ini\t*\tAircraftType,BuildingType,InfantryType,UnitType\tclass\n"
	"Power\trules.ini\t*\tBuildingType\tinteger\n"
	"AALimit\trules.ini\tAI\tglobal rules\tinteger\n"
	"Gravity\trules.ini\tGeneral\tglobal rules\tinteger\n"
	"Veteran\trules.ini\tGeneral\tglobal rules\tfloating point\n"
	"Easy\trules.ini\t@difficulty\tdifficulty settings\tfloating point\n"
	"Image\tart.ini\t*\tAnimType\tstring\n"
	"TechLevel\tmap file\t@house\tHouse (per-scenario)\tinteger\n"
	"Damage\trules.ini\t*\tWeaponType\tinteger\n"
	"Projectile\trules.ini\t*\tWeaponType\tclass\n"
	"Warhead\trules.ini\t*\tWeaponType\tclass\n"
	"Arcing\trules.ini\t*\tBulletType\tboolean\n"
	"Verses\trules.ini\t*\tWarheadType\tstring\n"
	"Versus.{*}\trules.ini\t*\tWarheadType\tstring\n"
	"Versus.{*}.ForceFire\trules.ini\t*\tWarheadType\tboolean\n"
	"Weapon{1-18}\trules.ini\t*\tAircraftType,BuildingType,InfantryType,UnitType\tclass\n"
	"BurstDelay{0-3}\trules.ini\t*\tWeaponType\tinteger\n"
	"DockingOffset{0-}\tart.ini\t@image\tBuildingType\tpoint (x,y,z)\n"
	"FirePower\trules.ini\tEasy\tdifficulty settings\tfloating point\n"
	"FirePower\trules.ini\tDifficult\tdifficulty settings\tfloating point\n"
	"BuildSlowdown\trules.ini\tEasy\tdifficulty settings\tboolean\n"
	"BuildSlowdown\trules.ini\tDifficult\tdifficulty settings\tboolean\n"
	"Voxel\tart.ini\t@image\tAircraftType,BuildingType,InfantryType,UnitType\tboolean\n"
	"Trailer\tart.ini\t@image\tBulletType\tclass\n";


IniCheck::Catalog Load_Catalog(void)
{
	IniCheck::Catalog catalog;
	std::istringstream stream(CATALOG);
	std::string error;
	Check(catalog.Load(stream, error), "the inline catalog loads");
	return(catalog);
}


bool Has(IniCheck::Report const & report, IniCheck::FindingType type, char const * key, int line)
{
	for (IniCheck::Finding const & finding : report.Findings) {
		if (finding.Type == type && finding.Key == key && finding.Line == line) {
			return(true);
		}
	}
	return(false);
}


void Test_Values(void)
{
	using IniCheck::ValueKind;
	using IniCheck::Value_Fits;

	Check(Value_Fits(ValueKind::BOOLEAN, "yes") && Value_Fits(ValueKind::BOOLEAN, "No") && Value_Fits(ValueKind::BOOLEAN, "true") && Value_Fits(ValueKind::BOOLEAN, "0"), "a boolean accepts yes, no, true and 0");
	Check(!Value_Fits(ValueKind::BOOLEAN, "maybe") && !Value_Fits(ValueKind::BOOLEAN, "2"), "a boolean refuses maybe and 2");
	Check(Value_Fits(ValueKind::BOOLEAN, "Yikes"), "a boolean reads only the first letter, as the engine does");

	Check(Value_Fits(ValueKind::INTEGER, "-12") && Value_Fits(ValueKind::INTEGER, "+7") && Value_Fits(ValueKind::INTEGER, "5 cells"), "an integer accepts a sign and trailing text");
	Check(Value_Fits(ValueKind::INTEGER, "$1F") && Value_Fits(ValueKind::INTEGER, "1Fh"), "an integer accepts $ and h hexadecimal");
	Check(!Value_Fits(ValueKind::INTEGER, "ten") && !Value_Fits(ValueKind::INTEGER, "$zz") && !Value_Fits(ValueKind::INTEGER, "-"), "an integer refuses ten, $zz and a bare sign");

	Check(Value_Fits(ValueKind::FLOAT, ".5") && Value_Fits(ValueKind::FLOAT, "25%") && Value_Fits(ValueKind::FLOAT, "3"), "a number accepts .5, 25% and 3");
	Check(!Value_Fits(ValueKind::FLOAT, "half"), "a number refuses half");

	Check(Value_Fits(ValueKind::POINT2, "1, -2") && !Value_Fits(ValueKind::POINT2, "1"), "a 2D point needs two whole numbers");
	Check(!Value_Fits(ValueKind::POINT2, "1.5,2"), "a 2D point refuses a fraction before the comma");
	Check(Value_Fits(ValueKind::POINT3, "1.5,2,3") && !Value_Fits(ValueKind::POINT3, "1,2"), "a 3D point needs three numbers");
	Check(Value_Fits(ValueKind::COLOR, "255,128,0") && !Value_Fits(ValueKind::COLOR, "red"), "a color needs three whole numbers");
	Check(Value_Fits(ValueKind::INTEGER_LIST, "1, 2,3") && !Value_Fits(ValueKind::INTEGER_LIST, "1,,3"), "a list of integers refuses an empty item");

	Check(Value_Fits(ValueKind::SEQUENCE, "0,1,0") && Value_Fits(ValueKind::SEQUENCE, "6, 6, 6") && Value_Fits(ValueKind::SEQUENCE, "-1,0,8,NW"), "a sequence takes three whole numbers and an optional facing");
	Check(Value_Fits(ValueKind::SEQUENCE, "1,2,3,S ; stand") && Value_Fits(ValueKind::SEQUENCE, "1,2,3,"), "a sequence ignores what follows its facing, and an empty facing is unset");
	Check(!Value_Fits(ValueKind::SEQUENCE, "1,2") && !Value_Fits(ValueKind::SEQUENCE, "1 ,2,3") && !Value_Fits(ValueKind::SEQUENCE, "1,2.5,3") && !Value_Fits(ValueKind::SEQUENCE, "$1,2,3"), "a sequence refuses two numbers, a blank before a comma, a fraction and hexadecimal");
	Check(!Value_Fits(ValueKind::SEQUENCE, "1,2,3,X") && !Value_Fits(ValueKind::SEQUENCE, "1,2,3,n") && !Value_Fits(ValueKind::SEQUENCE, "1,2,3,North"), "a sequence refuses a facing other than the eight names, in capitals");

	Check(Value_Fits(ValueKind::OTHER, "anything"), "a form the checker cannot test always fits");
	Check(IniCheck::Kind_From_Name("floating point") == ValueKind::FLOAT && IniCheck::Kind_From_Name("speed") == ValueKind::OTHER, "catalog value types map to forms");
}


void Test_Catalog(void)
{
	IniCheck::Catalog catalog;
	std::istringstream bad("Speed\trules.ini\t*\n");
	std::string error;
	Check(!catalog.Load(bad, error) && !error.empty(), "a catalog line without five fields is refused");

	IniCheck::Catalog good = Load_Catalog();
	Check(good.Find("Speed") != nullptr && good.Find("Speed")->size() == 2, "a key keeps every scope");
	Check(good.Find("speed") == nullptr && good.Find_Other_Case("speed") == "Speed", "lookups are case sensitive, with a case-blind hint");
	Check(good.Has_Section("rules.ini", "General") && !good.Has_Section("rules.ini", "@difficulty"), "only literal sections count as known sections");
	Check(good.Find("Weapon{1-18}") == nullptr && good.Count() == 24, "a key holding a range is kept as a pattern");
}


void Test_Patterns(void)
{
	IniCheck::KeyPattern pattern;
	Check(IniCheck::KeyPattern::Parse("Weapon{1-18}FLH", pattern) && pattern.Prefix == "Weapon" && pattern.Suffix == "FLH", "a pattern splits around its range");
	Check(pattern.Matches("Weapon1FLH") && pattern.Matches("Weapon18FLH"), "a pattern matches both ends of its range");
	Check(!pattern.Matches("Weapon0FLH") && !pattern.Matches("Weapon19FLH"), "a pattern refuses numbers outside its range");
	Check(!pattern.Matches("Weapon01FLH") && !pattern.Matches("WeaponFLH") && !pattern.Matches("Weapon1xFLH"), "a pattern refuses a leading zero, no number and other text");

	Check(IniCheck::KeyPattern::Parse("DockingOffset{0-}", pattern) && pattern.Matches("DockingOffset0") && pattern.Matches("DockingOffset250"), "a pattern with an open end takes any larger number");
	Check(!IniCheck::KeyPattern::Parse("Weapon{1}", pattern) && !IniCheck::KeyPattern::Parse("Weapon{5-2}", pattern) && !IniCheck::KeyPattern::Parse("Weapon", pattern), "a malformed range is refused");

	Check(IniCheck::KeyPattern::Parse("Tile{01-}Anim", pattern) && pattern.Width == 2 && pattern.Low == 1, "a lower bound with a leading zero sets the printed width");
	Check(pattern.Matches("Tile01Anim") && pattern.Matches("Tile09Anim") && pattern.Matches("Tile12Anim") && pattern.Matches("Tile100Anim"), "a padded pattern matches the numbers as %02d prints them");
	Check(!pattern.Matches("Tile1Anim") && !pattern.Matches("Tile00Anim") && !pattern.Matches("Tile012Anim") && !pattern.Matches("TileAnim"), "a padded pattern refuses an unpadded number, zero, extra zeros and no number");
	Check(IniCheck::KeyPattern::Parse("Territory{00-}", pattern) && pattern.Matches("Territory00") && pattern.Matches("Territory07") && !pattern.Matches("Territory0"), "a padded pattern may start at zero");
	Check(IniCheck::KeyPattern::Parse("Slot{01-12}", pattern) && pattern.Matches("Slot12") && !pattern.Matches("Slot13"), "a padded pattern keeps its upper bound");

	Check(IniCheck::KeyPattern::Parse("Versus.{*}", pattern) && pattern.Any && pattern.Prefix == "Versus." && pattern.Suffix.empty(), "a star pattern splits around its star");
	Check(pattern.Matches("Versus.heavy") && pattern.Matches("Versus.s_siren2"), "a star pattern matches a name");
	Check(!pattern.Matches("Versus.") && !pattern.Matches("Versus") && !pattern.Matches("Verses.heavy") && !pattern.Matches("Versus.heavy.ForceFire"), "a star pattern refuses no name, another prefix and a name with a dot");
	Check(IniCheck::KeyPattern::Parse("Versus.{*}.ForceFire", pattern) && pattern.Matches("Versus.heavy.ForceFire") && !pattern.Matches("Versus.heavy") && !pattern.Matches("Versus..ForceFire"), "a star pattern keeps its suffix");

	IniCheck::Catalog catalog = Load_Catalog();
	Check(catalog.Find_All("Versus.camo").size() == 1 && catalog.Find_All("Versus.camo.ForceFire").size() == 1 && catalog.Find_All("Versus.camo.Other").empty(), "the catalog finds a key through its star pattern");
	Check(catalog.Find_All("Weapon3").size() == 1 && catalog.Find_All("Weapon19").empty(), "the catalog finds a key through its pattern");
	Check(catalog.Find_All("DockingOffset7").size() == 1 && catalog.Find_All("DockingOffset7")[0]->File == "art.ini", "an art pattern keeps its scope");
}


void Test_References(void)
{
	IniCheck::Catalog catalog = Load_Catalog();
	char const text[] =
		"[VehicleTypes]\n"                   // 1
		"0=MYTANK\n"                         // 2
		"[MYTANK]\n"                         // 3
		"Primary=MYGUN\n"                    // 4
		"Weapon2=OTHERGUN\n"                 // 5
		"Weapon01=ZEROGUN\n"                 // 6
		"Projectile=NOTREAD\n"               // 7
		"[MYGUN]\n"                          // 8
		"Damage=ten\n"                       // 9
		"Projectile=MYSHELL\n"               // 10
		"Warhead=MYWARHEAD\n"                // 11
		"BurstDelay3=5\n"                    // 12
		"BurstDelay4=5\n"                    // 13
		"[OTHERGUN]\n"                       // 14
		"Speeed=1\n"                         // 15
		"[MYSHELL]\n"                        // 16
		"Arcing=maybe\n"                     // 17
		"[MYWARHEAD]\n"                      // 18
		"Verses=100%\n"                      // 19
		"Damage=5\n"                         // 20
		"[ZEROGUN]\n"                        // 21
		"Damage=1\n"                         // 22
		"[NOTREAD]\n"                        // 23
		"Arcing=yes\n";                      // 24

	IniCheck::Report const report = IniCheck::Check_Rules(catalog, text);

	Check(Has(report, IniCheck::FindingType::BAD_VALUE, "Damage", 9), "a weapon named by Primary= is checked as a weapon");
	Check(Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Speeed", 15), "a weapon named by a numbered Weapon key is checked");
	Check(Has(report, IniCheck::FindingType::BAD_VALUE, "Arcing", 17), "a projectile named by the weapon's Projectile= is checked");
	Check(Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Damage", 20), "a warhead named by the weapon's Warhead= is checked as a warhead");
	Check(!Has(report, IniCheck::FindingType::UNKNOWN_KEY, "BurstDelay3", 12) && Has(report, IniCheck::FindingType::UNKNOWN_KEY, "BurstDelay4", 13), "a numbered key is read only inside its range");
	Check(Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Weapon01", 6) && Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Projectile", 7), "keys the type does not read are reported");
	Check(report.Findings.size() == 7, "nothing else is reported");
	Check(report.UncheckedSections.size() == 2 && report.UncheckedSections[0] == "ZEROGUN" && report.UncheckedSections[1] == "NOTREAD", "a reference from a key the type does not read is not followed");
}


void Test_Difficulty(void)
{
	IniCheck::Catalog catalog = Load_Catalog();
	char const text[] =
		"[Easy]\n"                          // 1
		"FirePower=1.1\n"                   // 2
		"BuildSlowdown=maybe\n"             // 3
		"Cost=1\n"                          // 4
		"[Difficult]\n"                     // 5
		"FirePower=big\n"                   // 6
		"BuildSlowdown=no\n"                // 7
		"[VehicleTypes]\n"                  // 8
		"0=MYTANK\n"                        // 9
		"[MYTANK]\n"                        // 10
		"FirePower=1\n"                     // 11
		"[Hard]\n"                          // 12
		"FirePower=1\n";                    // 13

	IniCheck::Report const report = IniCheck::Check_Rules(catalog, text);

	Check(Has(report, IniCheck::FindingType::BAD_VALUE, "BuildSlowdown", 3) && Has(report, IniCheck::FindingType::BAD_VALUE, "FirePower", 6), "a difficulty section's values are checked by its keys' forms");
	Check(Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Cost", 4), "a key the catalog does not give a difficulty section is reported");
	Check(Has(report, IniCheck::FindingType::UNKNOWN_KEY, "FirePower", 11), "a difficulty key in a vehicle section is reported");
	Check(report.Findings.size() == 4, "nothing else is reported");
	Check(report.UncheckedSections.size() == 1 && report.UncheckedSections[0] == "Hard", "a section the engine does not read as a difficulty is left unchecked");
}


void Test_Art_Placement(void)
{
	IniCheck::Catalog catalog = Load_Catalog();
	char const rules[] =
		"[VehicleTypes]\n"                  // 1
		"0=MYTANK\n"                        // 2
		"1=MYTRUCK\n"                       // 3
		"[BuildingTypes]\n"                 // 4
		"0=MYPLANT\n"                       // 5
		"[Animations]\n"                    // 6
		"0=MYFLASH\n"                       // 7
		"[MYTANK]\n"                        // 8
		"Primary=MYGUN\n"                   // 9
		"[MYTRUCK]\n"                       // 10
		"Image=MYTANK\n"                    // 11
		"[MYPLANT]\n"                       // 12
		"Image=MYSKIN\n"                    // 13
		"[MYGUN]\n"                         // 14
		"Projectile=MYSHELL\n"              // 15
		"[MYSHELL]\n"                       // 16
		"Image=MYSHELLART\n"                // 17
		"Arcing=yes\n"                      // 18
		"[MYWARHEAD]\n"                     // 19
		"Verses=100%\n";                    // 20

	char const art[] =
		"[MYTANK]\n"                        // 1
		"Voxel=yes\n"                       // 2
		"Voxel=maybe\n"                     // 3
		"DockingOffset0=1,2,3\n"            // 4
		"[MYTRUCK]\n"                       // 5
		"Voxel=yes\n"                       // 6
		"[MYPLANT]\n"                       // 7
		"Voxel=yes\n"                       // 8
		"[MYSKIN]\n"                        // 9
		"DockingOffset1=1,2\n"              // 10
		"Voxel=yes\n"                       // 11
		"[MYFLASH]\n"                       // 12
		"Image=FLASHART\n"                  // 13
		"Voxel=yes\n"                       // 14
		"[MYSHELLART]\n"                    // 15
		"Trailer=MYTRAIL\n"                 // 16
		"Voxel=yes\n"                       // 17
		"[MYSHELL]\n"                       // 18
		"Trailer=MYTRAIL\n"                 // 19
		"[MYGUN]\n"                         // 20
		"Voxel=yes\n";                      // 21

	IniCheck::Report const report = IniCheck::Check_Art(catalog, art, rules);

	Check(Has(report, IniCheck::FindingType::BAD_VALUE, "Voxel", 3), "an object's art section takes the art key forms");
	Check(Has(report, IniCheck::FindingType::UNKNOWN_KEY, "DockingOffset0", 4), "a structure art key in a vehicle's art section is reported");
	Check(!Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Voxel", 2) && !Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Voxel", 11), "a section is checked as the kinds that read it");
	Check(Has(report, IniCheck::FindingType::BAD_VALUE, "DockingOffset1", 10), "the section an Image= names is checked as that structure's art");
	Check(Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Voxel", 14) && !Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Image", 13), "an animation reads the section of its own name");
	Check(!Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Trailer", 16) && Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Voxel", 17), "a projectile with an Image= reads that section as a projectile");
	Check(report.UncheckedSections.size() == 4 && report.UncheckedSections[0] == "MYTRUCK" && report.UncheckedSections[1] == "MYPLANT" && report.UncheckedSections[2] == "MYSHELL" && report.UncheckedSections[3] == "MYGUN",
		"a type's own name is unchecked when its Image= names another section, and a weapon has no art section");
	Check(report.Findings.size() == 5, "nothing else is reported");
}


char const THEATER_CATALOG[] =
	"RampBase\ttheater control file\tGeneral\ttile controls\tinteger\n"
	"TilesInSet\ttheater control file\t@tile-set\ttile controls\tinteger\n"
	"LastTilesInSet\ttheater control file\t@tile-set\ttile controls\tinteger\n"
	"SetName\ttheater control file\t@tile-set\ttile controls\tstring\n"
	"Morphable\ttheater control file\t@tile-set\ttile controls\tboolean\n"
	"Tile{01-}Anim\ttheater control file\t@tile-set-name\ttile controls\tstring\n"
	"Tile{01-}XOffset\ttheater control file\t@tile-set-name\ttile controls\tinteger\n"
	"RampBase\trules.ini\tGeneral\tglobal rules\tstring\n";


void Test_Theater(void)
{
	IniCheck::Catalog catalog;
	std::istringstream stream(THEATER_CATALOG);
	std::string error;
	Check(catalog.Load(stream, error), "the theater catalog loads");

	char const text[] =
		"[General]\n"                       // 1
		"RampBase=two\n"                    // 2
		"Bogus=1\n"                         // 3
		"[TileSet0000]\n"                   // 4
		"SetName=Clear\n"                   // 5
		"TilesInSet=4\n"                    // 6
		"Morphable=maybe\n"                 // 7
		"Tile01Anim=FLAG\n"                 // 8
		"[Clear]\n"                         // 9
		"Tile01Anim=FLAG\n"                 // 10
		"Tile02XOffset=wide\n"              // 11
		"Tile1Anim=FLAG\n"                  // 12
		"Tile02Bogus=1\n"                   // 13
		"[TileSet0001]\n"                   // 14
		"SetName=Water\n"                   // 15
		"TilesInSet=$10\n"                  // 16
		"Morphable=no\n"                    // 17
		"[Water]\n"                         // 18
		"Tile12Anim=WAVE\n"                 // 19
		"[TileSet0002]\n"                   // 20
		"SetName=Cliffs\n"                  // 21
		"TilesInSet=-1\n"                   // 22
		"[Cliffs]\n"                        // 23
		"Tile01Anim=ROCK\n"                 // 24
		"[TileSet0003]\n"                   // 25
		"TilesInSet=2\n";                   // 26

	IniCheck::Report const report = IniCheck::Check_Theater(catalog, text);

	Check(Has(report, IniCheck::FindingType::BAD_VALUE, "RampBase", 2) && Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Bogus", 3), "General is checked against the theater file's keys, not the rules'");
	Check(Has(report, IniCheck::FindingType::BAD_VALUE, "Morphable", 7), "a tile set section's values are checked by their forms");
	Check(Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Tile01Anim", 8), "a per-tile key in the TileSet section itself is reported, because the engine reads it from the SetName section");
	Check(!Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Tile01Anim", 10) && Has(report, IniCheck::FindingType::BAD_VALUE, "Tile02XOffset", 11), "the section a set's SetName= names takes the padded per-tile keys");
	Check(Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Tile1Anim", 12) && Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Tile02Bogus", 13), "an unpadded per-tile key and an unknown one are reported");
	Check(!Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Tile12Anim", 19) && !Has(report, IniCheck::FindingType::BAD_VALUE, "TilesInSet", 16), "a hexadecimal TilesInSet keeps the chain going");
	Check(report.Findings.size() == 7, "nothing else is reported");
	Check(report.UncheckedSections.size() == 3 && report.UncheckedSections[0] == "TileSet0002" && report.UncheckedSections[1] == "Cliffs" && report.UncheckedSections[2] == "TileSet0003",
		"the sets from the first with a negative TilesInSet on are never read, and neither is their SetName section");

	char const gap[] =
		"[TileSet0000]\n"
		"TilesInSet=1\n"
		"[TileSet0002]\n"
		"TilesInSet=1\n"
		"Morphable=maybe\n";
	IniCheck::Report const after_gap = IniCheck::Check_Theater(catalog, gap);
	Check(after_gap.Findings.empty() && after_gap.UncheckedSections.size() == 1 && after_gap.UncheckedSections[0] == "TileSet0002", "a set after a missing TileSet section is left unchecked");

	char const no_count[] =
		"[TileSet0000]\n"
		"SetName=Clear\n"
		"[Clear]\n"
		"Tile01Anim=FLAG\n";
	IniCheck::Report const without = IniCheck::Check_Theater(catalog, no_count);
	Check(without.UncheckedSections.size() == 2, "a TileSet section without TilesInSet ends the chain");

	IniCheck::Report const as_rules = IniCheck::Check_Rules(catalog, "[General]\nRampBase=two\n");
	Check(as_rules.Findings.empty(), "the theater file's scopes are not used on a rules file");
}


char const SEQUENCE_CATALOG[] =
	"Sequence\tart.ini\t@image\tInfantryType\tstring\n"
	"Crawls\tart.ini\t@image\tInfantryType\tboolean\n"
	"FireUp\tart.ini\t@image\tInfantryType\tinteger\n"
	"Ready\tart.ini\t@sequence\tInfantryType\tinfantry sequence\n"
	"Walk\tart.ini\t@sequence\tInfantryType\tinfantry sequence\n"
	"Down\tart.ini\t@sequence\tInfantryType\tinfantry sequence\n"
	"Up\tart.ini\t@sequence\tInfantryType\tinfantry sequence\n"
	"FireUp\tart.ini\t@sequence\tInfantryType\tinfantry sequence\n";


void Test_Sequences(void)
{
	IniCheck::Catalog catalog;
	std::istringstream stream(SEQUENCE_CATALOG);
	std::string error;
	Check(catalog.Load(stream, error), "the sequence catalog loads");
	Check(IniCheck::Kind_From_Name("infantry sequence") == IniCheck::ValueKind::SEQUENCE, "the catalog names the sequence form");

	char const rules[] =
		"[InfantryTypes]\n"                 // 1
		"0=E1\n"                            // 2
		"1=E2\n"                            // 3
		"[VehicleTypes]\n"                  // 4
		"0=MTNK\n"                          // 5
		"[E2]\n"                            // 6
		"Image=GGI\n";                      // 7

	char const art[] =
		"[E1]\n"                            // 1
		"Sequence=DoE1\n"                   // 2
		"FireUp=3\n"                        // 3
		"[GGI]\n"                           // 4
		"Sequence=DoGGI\n"                  // 5
		"[E2]\n"                            // 6
		"Sequence=DoUnused\n"               // 7
		"[MTNK]\n"                          // 8
		"Sequence=DoTank\n"                 // 9
		"[DoE1]\n"                          // 10
		"Ready=0,1,0\n"                     // 11
		"Walk=6,6,6,N\n"                    // 12
		"FireUp=58,6,6\n"                   // 13
		"Down=1,2\n"                        // 14
		"Up=1 ,2,3\n"                       // 15
		"Crawls=yes\n"                      // 16
		"[DoGGI]\n"                         // 17
		"Walk=6,6,6,X\n"                    // 18
		"Ready=0,1,0,SW\n"                  // 19
		"[DoUnused]\n"                      // 20
		"Walk=bad\n"                        // 21
		"[DoTank]\n"                        // 22
		"Walk=bad\n";                       // 23

	IniCheck::Report const report = IniCheck::Check_Art(catalog, art, rules);

	Check(!Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Sequence", 2) && !Has(report, IniCheck::FindingType::UNKNOWN_KEY, "FireUp", 3), "an infantry type's art section keeps its own keys, including Sequence=");
	Check(!Has(report, IniCheck::FindingType::BAD_VALUE, "Ready", 11) && !Has(report, IniCheck::FindingType::BAD_VALUE, "Walk", 12) && !Has(report, IniCheck::FindingType::BAD_VALUE, "FireUp", 13), "the section Sequence= names takes do-strings, including keys the art section reads as numbers");
	Check(Has(report, IniCheck::FindingType::BAD_VALUE, "Down", 14) && Has(report, IniCheck::FindingType::BAD_VALUE, "Up", 15), "a do-string the engine cannot scan is reported");
	Check(Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Crawls", 16), "an art key in a sequence section is reported");
	Check(Has(report, IniCheck::FindingType::BAD_VALUE, "Walk", 18) && !Has(report, IniCheck::FindingType::BAD_VALUE, "Ready", 19), "the sequence of a type whose Image= names another section is placed through that section");
	Check(report.Findings.size() == 5, "nothing else is reported");
	Check(Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Sequence", 9), "a vehicle's art section does not read Sequence=");
	Check(report.UncheckedSections.size() == 3 && report.UncheckedSections[0] == "E2" && report.UncheckedSections[1] == "DoUnused" && report.UncheckedSections[2] == "DoTank",
		"a Sequence= in a section no infantry type reads is not followed");
}


void Test_Rules(void)
{
	IniCheck::Catalog catalog = Load_Catalog();
	char const text[] =
		"\xEF\xBB\xBF[General]\r\n"         // 1
		"Gravity=6\r\n"                     // 2
		"Speeed=5 ; misspelled\r\n"         // 3
		"AALimit=10\r\n"                    // 4
		"Veteran=fast\r\n"                  // 5
		"\r\n"                              // 6
		"[VehicleTypes]\r\n"                // 7
		"0=MYTANK\r\n"                      // 8
		"[BuildingTypes]\r\n"               // 9
		"0=MYPLANT\r\n"                     // 10
		"[MYTANK]\r\n"                      // 11
		"Speed=6\r\n"                       // 12
		"speed=6\r\n"                       // 13
		"Crusher=maybe\r\n"                 // 14
		"Power=100\r\n"                     // 15
		"Primary=MYGUN\r\n"                 // 16
		"=orphan\r\n"                       // 17
		"Empty=\r\n"                        // 18
		"[MYPLANT]\r\n"                     // 19
		"Power=100\r\n"                     // 20
		"Crusher=yes\r\n"                   // 21
		"[MYGUN]\r\n"                       // 22
		"Damage=10\r\n"                     // 23
		"[ORPHAN]\r\n"                      // 24
		"Damage=10\r\n";                    // 25

	IniCheck::Report const report = IniCheck::Check_Rules(catalog, text);

	Check(Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Speeed", 3), "a misspelled key is reported with its line");
	Check(Has(report, IniCheck::FindingType::UNKNOWN_KEY, "AALimit", 4), "a key read only in another section is reported");
	Check(Has(report, IniCheck::FindingType::BAD_VALUE, "Veteran", 5), "a value the engine cannot read is reported");
	Check(Has(report, IniCheck::FindingType::WRONG_CASE, "speed", 13), "a key in the wrong case is reported as such");
	Check(Has(report, IniCheck::FindingType::BAD_VALUE, "Crusher", 14), "an object section's values are checked by the type's form");
	Check(Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Power", 15), "a key of another type kind is reported");
	Check(Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Crusher", 21), "a vehicle key in a structure section is reported");
	Check(report.Findings.size() == 7, "nothing else is reported, including lines the engine skips");
	std::string section_kinds;
	std::string literal_kinds = "unset";
	for (IniCheck::Finding const & finding : report.Findings) {
		if (finding.Key == "Power" && finding.Line == 15) {
			section_kinds = finding.Kinds;
		}
		if (finding.Key == "Speeed") {
			literal_kinds = finding.Kinds;
		}
	}
	Check(section_kinds == "UnitType" && literal_kinds.empty(), "a finding names the type kinds of its section, and none for a literal section");
	Check(report.UncheckedSections.size() == 1 && report.UncheckedSections[0] == "ORPHAN", "a section no list or reference names is left unchecked");

	bool ordered = true;
	for (std::size_t index = 1; index < report.Findings.size(); index++) {
		if (report.Findings[index - 1].Line > report.Findings[index].Line) {
			ordered = false;
		}
	}
	Check(ordered, "findings come in line order");

	IniCheck::Report const art = IniCheck::Check_Rules(catalog, text, "art.ini");
	Check(Has(art, IniCheck::FindingType::UNKNOWN_KEY, "Speed", 12) && !Has(art, IniCheck::FindingType::UNKNOWN_KEY, "Gravity", 2), "only the named file's scopes are used");

	Check(IniCheck::Format(report.Findings.front()) == "line 3: [General] Speeed=5: the engine does not read this key in this section", "a finding formats as one line");
}


void Test_Art(void)
{
	IniCheck::Catalog const catalog = Load_Catalog();
	char const rules[] =
		"[VehicleTypes]\n"
		"1=MTNK\n"
		"2=HTNK\n"
		"[HTNK]\n"
		"Image=APOC\n";
	char const art[] =
		"[MTNK]\n"
		"Voxel=yes\n"
		"Bogus=1\n"
		"[APOC]\n"
		"Voxel=maybe\n"
		"[HTNK]\n"
		"Voxel=yes\n";
	IniCheck::Report const report = IniCheck::Check_Art(catalog, art, rules);
	Check(Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Bogus", 3) && !Has(report, IniCheck::FindingType::BAD_VALUE, "Voxel", 2), "a type's art section is checked under its own name");
	Check(Has(report, IniCheck::FindingType::BAD_VALUE, "Voxel", 5), "a type with Image= is checked under the image's section");
	Check(report.UncheckedSections.size() == 1 && report.UncheckedSections.front() == "HTNK", "a type's own name is not its art section when Image= names another");
}


void Test_Map_Listing(void)
{
	IniCheck::Catalog const catalog = Load_Catalog();
	char const map[] =
		"[Houses]\n"
		"0=Americans\n"
		"[Americans]\n"
		"TechLevel=8\n"
		"Bogus=1\n"
		"[MTNK]\n"
		"Crusher=maybe\n";
	IniCheck::Report const report = IniCheck::Check_Map(catalog, map, "[VehicleTypes]\n1=MTNK\n");
	Check(Has(report, IniCheck::FindingType::BAD_VALUE, "Crusher", 7), "a map override of a type the rules list is checked");
	Check(!Has(report, IniCheck::FindingType::UNKNOWN_KEY, "TechLevel", 4) && Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Bogus", 5), "a house the map lists is checked against the map's house keys");
	IniCheck::Report const alone = IniCheck::Check_Map(catalog, map, "");
	Check(!Has(alone, IniCheck::FindingType::BAD_VALUE, "Crusher", 7), "without the rules' lists the map's type section is not placed");
}


void Test_Task_Force_Members(void)
{
	IniCheck::Catalog const catalog = Load_Catalog();
	char const map[] =
		"[TaskForces]\n"
		"0=ONE\n"
		"[ONE]\n"
		"0=1,POLARB\n"
		"5=2,E1\n"
		"6=1,E1\n"
		"Bogus=1\n";
	IniCheck::Report const report = IniCheck::Check_Map(catalog, map, "");
	Check(!Has(report, IniCheck::FindingType::UNKNOWN_KEY, "0", 4) && !Has(report, IniCheck::FindingType::UNKNOWN_KEY, "5", 5), "a task force's member slots 0 to 5 are read keys");
	Check(Has(report, IniCheck::FindingType::UNKNOWN_KEY, "6", 6) && Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Bogus", 7), "a task force key past slot 5 or with another name is still reported");
}


void Test_Base_Nodes(void)
{
	IniCheck::Catalog const catalog = Load_Catalog();
	char const map[] =
		"[Houses]\n"
		"0=RU2 House\n"
		"[RU2 House]\n"
		"NodeCount=2\n"
		"000=NAHAND,135,200\n"
		"001=NAWALL,136,204\n"
		"002=NAWALL,141,204\n"
		"3=NAWALL,141,209\n";
	IniCheck::Report const report = IniCheck::Check_Map(catalog, map, "");
	Check(!Has(report, IniCheck::FindingType::UNKNOWN_KEY, "000", 5) && !Has(report, IniCheck::FindingType::UNKNOWN_KEY, "001", 6), "a house's base nodes below NodeCount are read keys");
	Check(Has(report, IniCheck::FindingType::UNKNOWN_KEY, "002", 7) && Has(report, IniCheck::FindingType::UNKNOWN_KEY, "3", 8), "a base node at or past NodeCount, or not written with three digits, is still reported");
}


void Test_Rules_Overlay(void)
{
	IniCheck::Catalog const catalog = Load_Catalog();
	char const overlay[] =
		"[MTNK]\n"
		"Crusher=maybe\n"
		"[InfantryTypes]\n"
		"900=NEWGI\n"
		"[NEWGI]\n"
		"Speed=fast\n"
		"Bogus=1\n";
	IniCheck::Report const report = IniCheck::Check_Rules_Overlay(catalog, overlay, "[VehicleTypes]\n1=MTNK\n");
	Check(Has(report, IniCheck::FindingType::BAD_VALUE, "Crusher", 2), "an overlay's section for a type the rules list is checked");
	Check(Has(report, IniCheck::FindingType::BAD_VALUE, "Speed", 6) && Has(report, IniCheck::FindingType::UNKNOWN_KEY, "Bogus", 7), "a type the overlay lists itself is checked");
	IniCheck::Report const alone = IniCheck::Check_Rules(catalog, overlay);
	Check(!Has(alone, IniCheck::FindingType::BAD_VALUE, "Crusher", 2), "checked as a rules file of its own, the overlay's type section is not placed");
}


void Test_Stop(void)
{
	IniCheck::Catalog const catalog = Load_Catalog();
	char const rules[] = "[General]\nBogus=1\n";
	std::stop_source stop;
	Check(IniCheck::Check_Rules(catalog, rules, "rules.ini", stop.get_token()).Findings.size() == 1, "a check that may be stopped finds the same");
	stop.request_stop();
	Check(IniCheck::Check_Rules(catalog, rules, "rules.ini", stop.get_token()).Findings.empty()
		&& IniCheck::Check_Rules_Overlay(catalog, rules, "", stop.get_token()).Findings.empty()
		&& IniCheck::Check_Map(catalog, rules, "", stop.get_token()).Findings.empty()
		&& IniCheck::Check_Art(catalog, rules, "", stop.get_token()).UncheckedSections.empty(), "a check asked to stop checks no further section");
}

}


int main(void)
{
	Test_Values();
	Test_Catalog();
	Test_Patterns();
	Test_Rules();
	Test_Art();
	Test_Map_Listing();
	Test_Task_Force_Members();
	Test_Base_Nodes();
	Test_Rules_Overlay();
	Test_References();
	Test_Difficulty();
	Test_Art_Placement();
	Test_Theater();
	Test_Sequences();
	Test_Stop();

	std::printf("\n%d failure(s)\n", Failures);
	return(Failures == 0 ? 0 : 1);
}

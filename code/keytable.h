/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <optional>
#include <string>
#include <type_traits>
#include <vector>

#include "ccini.h"
#include "crc.h"
#include "findmake.h"
#include "optionalkeys.h"
#include "mission.h"
#include "phobostarget.h"
#include "point.h"
#include "rgb.h"
#include "suprkeys.h"
#include "typelist.h"


/*
 * A structure of INI keys with one table that reads, saves and checks all of them. The structure has a static template
 * Each(self, visit) that calls visit("Key", self.Member) for each key; the type of the member decides how the key is read. A key
 * the section leaves out keeps the value the member has.
 */
namespace KeyTable
{
	// A list of kinds of target and a list of houses, as PhobosRules::TARGET_* and HOUSE_* flags.
	struct TargetFlags
	{
		unsigned Flags = PhobosRules::TARGET_ALL;
	};

	struct HouseFlags
	{
		unsigned Flags = PhobosRules::HOUSE_ALL;
	};

	// A key that holds one name out of a table.
	template<auto const & NAMES>
	struct Choice
	{
		unsigned Value = NAMES[0].Value;
	};

	// A key that holds a list of names out of a table, whose first entry is the default.
	template<auto const & NAMES>
	struct Choices
	{
		unsigned Value = NAMES[0].Value;
	};

	// The sound a key names.
	struct Sound
	{
		int Voc = VOC_NONE;
	};

	// A distance the key gives in cells, in leptons.
	struct Distance
	{
		void Read(CCINIClass const & ini, char const * section, char const * key)
		{
			if (ini.Is_Present(section, key)) {
				Leptons = (int)(ini.Get_Float(section, key, 0.0) * CELL_LEPTON_W);
			}
		}

		template<class S>
		void Serialize(S & stream) {stream.Serialize(Leptons);}

		void Compute_CRC(CRCEngine & crc) const
		{
			crc(Leptons.has_value());
			crc(Leptons.value_or(0));
		}

		std::optional<int> Leptons;
	};

	// The name of a shape file, with its extension. Empty when it is not set.
	struct ShapeName
	{
		void Read(CCINIClass const & ini, char const * section, char const * key)
		{
			if (ini.Is_Present(section, key)) {
				File = ini.Get_String(section, key);
				if (!File.empty() && File.find('.') == std::string::npos) {
					File += ".SHP";
				}
			}
		}

		template<class S>
		void Serialize(S & stream) {stream.Serialize(File);}

		void Compute_CRC(CRCEngine &) const {}

		std::string File;
	};

	// The land types a key lists, a bit for each.
	inline constexpr PhobosRules::FlagName LAND_NAMES[] = {
		{"none", 0}, {"clear", 1u << 0}, {"road", 1u << 1}, {"water", 1u << 2}, {"rock", 1u << 3}, {"wall", 1u << 4}, {"tiberium", 1u << 5},
		{"beach", 1u << 6}, {"rough", 1u << 7}, {"ice", 1u << 8}, {"railroad", 1u << 9}, {"tunnel", 1u << 10}, {"weeds", 1u << 11},
	};

	struct LandFlags
	{
		void Read(CCINIClass const & ini, char const * section, char const * key)
		{
			if (ini.Is_Present(section, key)) {
				Flags = Get_Phobos_Flags(ini, section, key, 0u, LAND_NAMES);
			}
		}

		template<class S>
		void Serialize(S & stream) {stream.Serialize(Flags);}

		void Compute_CRC(CRCEngine & crc) const
		{
			crc(Flags.has_value());
			crc((int)Flags.value_or(0));
		}

		bool Holds(LandType land, unsigned fallback) const {return((Flags.value_or(fallback) & (1u << land)) != 0);}

		std::optional<unsigned> Flags;
	};

	// A list of houses a key may leave out.
	struct MaybeHouses
	{
		void Read(CCINIClass const & ini, char const * section, char const * key)
		{
			if (ini.Is_Present(section, key)) {
				Flags = Get_Affected_Houses(ini, section, key, PhobosRules::HOUSE_ALL);
			}
		}

		template<class S>
		void Serialize(S & stream) {stream.Serialize(Flags);}

		void Compute_CRC(CRCEngine & crc) const
		{
			crc(Flags.has_value());
			crc((int)Flags.value_or(0));
		}

		std::optional<unsigned> Flags;
	};

	// The mission a key names, MISSION_NONE when it is not set.
	struct Mission
	{
		void Read(CCINIClass const & ini, char const * section, char const * key)
		{
			if (ini.Is_Present(section, key)) {
				Value = MissionClass::Mission_From_Name(ini.Get_String(section, key).c_str());
			}
		}

		template<class S>
		void Serialize(S & stream) {stream.Serialize(Value);}

		void Compute_CRC(CRCEngine & crc) const {crc((int)Value);}

		MissionType Value = MISSION_NONE;
	};

	// The type a key names, apart from a key that is not set: "none" is a value of its own.
	template<class T>
	struct Named
	{
		void Read(CCINIClass const & ini, char const * section, char const * key)
		{
			if (ini.Is_Present(section, key)) {
				IsSet = true;
				Type = TGet_Class(ini, section, key, Type);
			}
		}

		template<class S>
		void Serialize(S & stream)
		{
			stream.Serialize(Type);
			stream.Serialize(IsSet);
		}

		void Compute_CRC(CRCEngine & crc) const
		{
			crc(IsSet);
			crc(Type != nullptr ? Type->Name() : "");
		}

		T const * Value_Or(T const * fallback) const {return(IsSet ? Type : fallback);}

		T const * Type = nullptr;
		bool IsSet = false;
	};

	// A speed as Speed= gives it, from 0 to 100, in the game's 256ths.
	struct Speed
	{
		void Read(CCINIClass const & ini, char const * section, char const * key)
		{
			double const percent = ini.Get_Float(section, key, -1.0);
			if (percent >= 0.0) {
				Value = std::min((int)(std::min(percent, 100.0) * 256.0 / 100.0), 255);
			}
		}

		template<class S>
		void Serialize(S & stream) {stream.Serialize(Value);}

		void Compute_CRC(CRCEngine & crc) const {crc(Value);}

		// Below zero when it is not set.
		int Value = -1;
	};

	struct Reader
	{
		CCINIClass const & Ini;
		char const * Section;

		void operator()(char const * key, bool & value) const {value = Ini.Get_Bool(Section, key, value);}
		void operator()(char const * key, int & value) const {value = Ini.Get_Int(Section, key, value);}
		void operator()(char const * key, double & value) const {value = Ini.Get_Float(Section, key, value);}
		void operator()(char const * key, std::optional<bool> & value) const {OptionalKeys::Read(Ini, Section, key, value);}
		void operator()(char const * key, std::optional<int> & value) const {OptionalKeys::Read(Ini, Section, key, value);}
		void operator()(char const * key, std::optional<double> & value) const
		{
			if (Ini.Is_Present(Section, key)) {
				value = Ini.Get_Float(Section, key, value.value_or(0.0));
			}
		}
		void operator()(char const * key, std::optional<RGBClass> & value) const
		{
			if (Ini.Is_Present(Section, key)) {
				value = Ini.Get_RGBClass(Section, key, value.value_or(RGBClass(0, 0, 0)));
			}
		}
		void operator()(char const * key, RGBClass & value) const {value = Ini.Get_RGBClass(Section, key, value);}
		void operator()(char const * key, TPoint2D<int> & value) const {value = Ini.Get_Point(Section, key, value);}
		void operator()(char const * key, std::optional<TPoint2D<int>> & value) const
		{
			if (Ini.Is_Present(Section, key)) {
				value = Ini.Get_Point(Section, key, value.value_or(TPoint2D<int>(0, 0)));
			}
		}
		void operator()(char const * key, std::string & value) const
		{
			if (Ini.Is_Present(Section, key)) {
				value = Ini.Get_String(Section, key);
			}
		}
		void operator()(char const * key, TargetFlags & value) const {value.Flags = Get_Affected_Targets(Ini, Section, key, value.Flags);}
		void operator()(char const * key, HouseFlags & value) const {value.Flags = Get_Affected_Houses(Ini, Section, key, value.Flags);}
		void operator()(char const * key, Sound & value) const {value.Voc = Ini.Get_VocType(Section, key, (VocType)value.Voc);}
		void operator()(char const * key, std::vector<int> & value) const {value = Get_Int_Vector(Ini, Section, key, value);}
		void operator()(char const * key, std::vector<double> & value) const {value = Get_Percent_List(Ini, Section, key, value);}

		template<auto const & NAMES>
		void operator()(char const * key, Choices<NAMES> & value) const {value.Value = Get_Phobos_Flags(Ini, Section, key, value.Value, NAMES);}

		template<auto const & NAMES>
		void operator()(char const * key, Choice<NAMES> & value) const {value.Value = Get_Phobos_Choice(Ini, Section, key, value.Value, NAMES);}

		void operator()(char const * key, TypeList<TechnoTypeClass const *> & value) const {SuperKeyParse::Techno_List(Ini.Get_String(Section, key), value);}
		void operator()(char const * key, WarheadTypeClass const * & value) const {value = SuperKeyParse::Warhead_Made(Ini.Get_String(Section, key), value);}
		void operator()(char const * key, WeaponTypeClass const * & value) const {value = SuperKeyParse::Weapon_Made(Ini.Get_String(Section, key), value);}

		// A value that reads itself, such as Keyframes.
		template<class T> requires requires(T & value, CCINIClass const & ini, char const * name) {value.Read(ini, name, name);}
		void operator()(char const * key, T & value) const {value.Read(Ini, Section, key);}

		template<class T>
		void operator()(char const * key, T * & value) const {value = TGet_Class(Ini, Section, key, value);}

		template<class T>
		void operator()(char const * key, TypeList<T const *> & value) const {value = TGet_TypeList<T>(Ini, Section, key, value);}
	};

	template<class S>
	struct Saver
	{
		S & Stream;

		void operator()(char const *, TargetFlags & value) const {Stream.Serialize(value.Flags);}
		void operator()(char const *, HouseFlags & value) const {Stream.Serialize(value.Flags);}
		void operator()(char const *, Sound & value) const {Stream.Serialize(value.Voc);}

		template<auto const & NAMES>
		void operator()(char const *, Choices<NAMES> & value) const {Stream.Serialize(value.Value);}

		template<auto const & NAMES>
		void operator()(char const *, Choice<NAMES> & value) const {Stream.Serialize(value.Value);}

		template<class T>
		void operator()(char const *, T & value) const {Stream.Serialize(value);}
	};

	// Turns each value into a number of its own, so a key that has its default can be left out of the rules check.
	struct Checker
	{
		std::vector<int> & Values;

		static void Add(CRCEngine & crc, bool value) {crc(value);}
		static void Add(CRCEngine & crc, int value) {crc(value);}
		static void Add(CRCEngine & crc, double value) {crc(value);}
		static void Add(CRCEngine & crc, RGBClass const & value) {crc((int)value.Get_Red()); crc((int)value.Get_Green()); crc((int)value.Get_Blue());}
		static void Add(CRCEngine & crc, TPoint2D<int> const & value) {crc(value.X); crc(value.Y);}
		static void Add(CRCEngine & crc, std::string const & value) {crc(value.c_str());}
		static void Add(CRCEngine & crc, TargetFlags const & value) {crc((int)value.Flags);}
		static void Add(CRCEngine & crc, HouseFlags const & value) {crc((int)value.Flags);}
		static void Add(CRCEngine & crc, Sound const & value) {crc(value.Voc);}

		template<auto const & NAMES>
		static void Add(CRCEngine & crc, Choices<NAMES> const & value) {crc((int)value.Value);}

		template<auto const & NAMES>
		static void Add(CRCEngine & crc, Choice<NAMES> const & value) {crc((int)value.Value);}

		template<class T>
		static void Add(CRCEngine & crc, std::optional<T> const & value)
		{
			crc(value.has_value());
			if (value) Add(crc, *value);
		}

		template<class T>
		static void Add(CRCEngine & crc, std::vector<T> const & value)
		{
			crc((int)value.size());
			for (T const & entry : value) Add(crc, entry);
		}

		template<class T> requires requires(T const & value, CRCEngine & crc) {value.Compute_CRC(crc);}
		static void Add(CRCEngine & crc, T const & value) {value.Compute_CRC(crc);}

		template<class T> requires std::is_class_v<T>
		static void Add(CRCEngine & crc, T const * value) {crc(value != nullptr ? value->Name() : "");}

		template<class T>
		static void Add(CRCEngine & crc, TypeList<T const *> const & value)
		{
			crc(value.Count());
			for (int index = 0; index < value.Count(); index++) Add(crc, value[index]);
		}

		template<class T>
		void operator()(char const *, T const & value) const
		{
			CRCEngine crc;
			Add(crc, value);
			Values.push_back(crc());
		}
	};

	// Forgets a type that is going away.
	struct Forgetter
	{
		void const * Target;

		template<class T> requires std::is_class_v<T>
		void operator()(char const *, T * & value) const {if (value == Target) value = nullptr;}

		template<class T>
		void operator()(char const *, TypeList<T const *> & value) const {value.Delete((T const *)Target);}

		template<class T>
		void operator()(char const *, T &) const {}
	};

	template<class KEYS>
	void Detach(KEYS & keys, void const * target)
	{
		KEYS::Each(keys, Forgetter{target});
	}

	template<class KEYS>
	void Read(KEYS & keys, CCINIClass const & ini, char const * section)
	{
		KEYS::Each(keys, Reader{ini, section});
	}

	template<class KEYS, class S>
	void Serialize(KEYS & keys, S & stream)
	{
		KEYS::Each(keys, Saver<S>{stream});
	}

	template<class KEYS>
	void Compute_CRC(KEYS const & keys, CRCEngine & crc)
	{
		static std::vector<int> const defaults = [] {
			std::vector<int> values;
			KEYS::Each(KEYS(), Checker{values});
			return(values);
		}();
		std::vector<int> values;
		KEYS::Each(keys, Checker{values});
		for (size_t index = 0; index < values.size(); index++) {
			if (values[index] != defaults[index]) {
				crc((int)index);
				crc(values[index]);
			}
		}
	}
}

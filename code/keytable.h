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

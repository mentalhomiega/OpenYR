/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

#pragma once

#include "ccini.h"
#include "phobosrules.h"
#include "savestream.h"

#include "crc.h"

#include <cstdio>
#include <optional>
#include <vector>


/*
 * A number that changes as an animation plays (the keyframes of Phobos). Each frame has the share of the animation at which its value
 * starts to hold, or the number of the picture. With Interpolation=linear the value moves evenly to that of the next frame.
 */
struct Keyframes
{
	struct Frame
	{
		double Share = -1.0;
		int Picture = -1;
		int Value = 0;

		void Serialize(SaveStreamClass & stream)
		{
			stream.Serialize(Share);
			stream.Serialize(Picture);
			stream.Serialize(Value);
		}

		double Start(int pictures) const {return(Picture >= 0 ? (pictures > 0 ? (double)Picture / pictures : 0.0) : Share);}
	};

	// The number of a key without keyframes.
	std::optional<int> Single;
	std::vector<Frame> Frames;
	bool IsLinear = false;

	bool Is_Set(void) const {return(Single.has_value() || !Frames.empty());}

	// The value at a picture of an animation with that many pictures: 0 before the first keyframe.
	int Value_At(int picture, int pictures) const
	{
		if (Frames.empty()) {
			return(Single.value_or(0));
		}
		std::vector<PhobosRules::KeyframeStart> starts;
		for (Frame const & frame : Frames) {
			starts.push_back({frame.Start(pictures), frame.Value});
		}
		return(PhobosRules::Keyframe_Value(starts, pictures > 0 ? (double)picture / pictures : 0.0, IsLinear));
	}

	// Reads key, or key.Keyframe0.Value, .Percentage and .Absolute and so on. A frame without a start is left out and ends the list.
	void Read(CCINIClass const & ini, char const * section, char const * key)
	{
		char name[96];
		std::snprintf(name, sizeof(name), "%s.Keyframe.ResetValues", key);
		if (ini.Get_Bool(section, name, false)) {
			Frames.clear();
		}
		for (size_t index = 0; ; index++) {
			Frame frame = index < Frames.size() ? Frames[index] : Frame();
			std::snprintf(name, sizeof(name), "%s.Keyframe%d.Percentage", key, (int)index);
			if (ini.Is_Present(section, name)) {
				frame.Share = ini.Get_Float(section, name, frame.Share);
				frame.Picture = -1;
			}
			std::snprintf(name, sizeof(name), "%s.Keyframe%d.Absolute", key, (int)index);
			frame.Picture = ini.Get_Int(section, name, frame.Picture);
			std::snprintf(name, sizeof(name), "%s.Keyframe%d.Value", key, (int)index);
			frame.Value = ini.Get_Int(section, name, frame.Value);
			if (frame.Share < 0.0 && frame.Picture < 0) {
				break;
			}
			if (index < Frames.size()) {
				Frames[index] = frame;
			} else {
				Frames.push_back(frame);
			}
		}
		std::snprintf(name, sizeof(name), "%s.Interpolation", key);
		if (ini.Is_Present(section, name)) {
			IsLinear = stricmp(ini.Get_String(section, name).c_str(), "linear") == 0;
		}
		if (ini.Is_Present(section, key)) {
			Single = ini.Get_Int(section, key, 0);
		}
	}

	void Compute_CRC(CRCEngine & crc) const
	{
		crc(Single.value_or(-1));
		crc(IsLinear);
		for (Frame const & frame : Frames) {
			crc(frame.Share);
			crc(frame.Picture);
			crc(frame.Value);
		}
	}

	void Serialize(SaveStreamClass & stream)
	{
		stream.Serialize(Single);
		stream.Serialize(Frames);
		stream.Serialize(IsLinear);
	}
};

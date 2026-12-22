/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <cstddef>
#include <cstdint>


namespace NetSemantic
{
	// The largest frame count the compressed response-time check and the max-ahead check accept.
	constexpr unsigned int LEGACY_MAX_AHEAD_LIMIT = 250;

	// The game speeds the game controls offer, 0 to SPEED_SETTING_COUNT - 1. OptionsClass::MAX_SPEED_SETTING
	// is defined as this count, so the network, recording and options ranges cannot drift apart.
	constexpr int SPEED_SETTING_COUNT = 7;

	/*
	 * The orders a peer has sent in all, from the total known so far and the 16-bit count in its latest packet, which
	 * starts again at zero after 65,535 orders. A packet older than the known total does not lower it.
	 */
	constexpr std::uint32_t Total_Orders_Sent(std::uint32_t known, std::uint16_t count) noexcept
	{
		std::int16_t const ahead = static_cast<std::int16_t>(static_cast<std::uint16_t>(count - static_cast<std::uint16_t>(known)));
		return(ahead > 0 ? known + static_cast<std::uint32_t>(ahead) : known);
	}

	bool Index_Is_Valid(int index, std::size_t count) noexcept;
	bool Subject_Owner_Is_Valid(int sender, int owner) noexcept;
	bool Is_Voted_Out(int votes, int players) noexcept;
	bool Game_Speed_Is_Valid(int game_speed) noexcept;
	int Clamp_Game_Speed(int game_speed) noexcept;
	bool Latency_Fudge_Is_Valid(int latency_fudge) noexcept;
	bool Animation_Type_Is_Valid(int animation, int none, std::size_t count) noexcept;
	bool Animation_Owner_Is_Valid(int owner, int none, std::size_t count) noexcept;
	bool Mission_Is_Valid(int mission, int none, std::size_t count) noexcept;
	bool Timing_Authority_Is_Valid(int sender, int master) noexcept;
	bool Response_Time_Is_Valid(unsigned int delay, unsigned int minimum_delay, unsigned int frame_send_rate, bool compressed) noexcept;
	bool Timing_Values_Are_Valid(unsigned int desired_frame_rate, unsigned int max_ahead, unsigned int frame_send_rate) noexcept;
}

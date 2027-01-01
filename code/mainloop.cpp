/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

#include "always.h"
#include "cameramoves.h"
#include "cinematic.h"

#include "mainloop.h"
#include "debugspawn.h"

#include "_bench.h"
#include "_command.h"
#include "_logic.h"
#include "_map.h"
#include "_palette.h"
#include "_rules.h"
#include "_surface.h"
#include "_tactica.h"
#include "_timer.h"
#include "_ui.h"
#include "_xmouse.h"
#include "audio/audioengine.h"
#include "agentbridge.h"
#include "autotest.h"
#include "beacon.h"
#include "bench.h"
#include "bgfxbackend.h"
#include "chat.h"
#include "command.h"
#include "conquer.h"
#include "data.h"
#include "debug.h"
#include "debugmode.h"
#include "dialog.h"
#include "dsurface.h"
#include "fog.h"
#include "framewait.h"
#include "hangwatch.h"
#include "messageboard.h"
#include "perfstat.h"
#include "init.h"
#include "globals.h"
#include "goptions.h"
#include "ipxmgr.h"
#include "language/language.h"
#include "logic.h"
#include "memfill.h"
#include "misc.h"
#include "mpscore.h"
#include "msgbox.h"
#include "monotonic.h"
#include "msgloop.h"
#include "mstimer.h"
#include "netdlg.h"
#include "nettiming.h"
#include "pcx.h"
#include "queue.h"
#include "renderscene.h"
#include "replay.h"
#include "rules.h"
#include "savemgr.h"
#include "scenario.h"
#include "scheme.h"
#include "session.h"
#include "slowframe.h"
#include "stats.h"
#include "stimer.h"
#include "syncrechook.h"
#include "surface.h"
#include "tactical.h"
#include "theme.h"
#include "timer.h"
#include "tracker.h"
#include "ui/uienginehost.h"
#include "ui/uishell.h"
#include "video.h"
#include "viewzoom.h"

#include "bench.hh"
#include "special.hh"

#include "phobosdebug.h"
#include <algorithm>
#include <cstring>
#include <float.h>
#include <xmmintrin.h>
#include "bullet.h"
#include "dbgprint.h"
#include "foot.h"
#include "object.h"

//
// Special module globals for recording and playback
//
int TeamEvent = 0;			// 0 = no event, 1,2,3 = team event type
int TeamNumber = 0;			// which team was selected? (1-9)

void Message_Input(KeyNumType &input);
void Sync_Delay(void);
void Multiplayer_Debug_Print(void);
static void Do_Record_Playback(void);


/// <summary>
/// Captures the visible screen to a movie sequence.
/// This routine grabs the client area of the game window into an off screen surface
/// each time it is called, and when the sequence is full it writes the whole thing out
/// as numbered PCX files. It is a debugging aid and does nothing unless motion capture
/// has been switched on.
/// </summary>
/// <remarks>Call this routine once per frame -- one call captures one frame of the
/// sequence.</remarks>
void Motion_Capture(void)
{
	if (Debug_MotionCapture) {
		static Surface ** _array = NULL;
		static int _sequence = 0;
		static int _seqsize = Rule->MovieTime * TICKS_PER_MINUTE;

		if (_array == NULL) {
			_array = new Surface * [_seqsize];
			memset(_array, '\0', _seqsize * sizeof(Surface*));
		}

		if (_array == NULL) {
			Debug_MotionCapture = false;
		}

		Rect rect = VisibleSurface->Get_Rect();

		/// Compensate for screen shake
		if (Map.ScreenX != 0 || Map.ScreenY != 0) {
			if (Map.ScreenX > 0) {
				rect.X += Map.ScreenX;
				rect.Width -= Map.ScreenX;
			} else if (Map.ScreenX < 0) {
				rect.Width += Map.ScreenX;
			}
			if (Map.ScreenY > 0) {
				rect.Y += Map.ScreenY;
				rect.Height -= Map.ScreenY;
			} else if (Map.ScreenY < 0) {
				rect.Height += Map.ScreenY;
			}
		}

		if (_sequence < _seqsize) {
			if (_array[_sequence] == NULL) {
				_array[_sequence] = new BSurface(rect.Width, rect.Height, 2);
			}

			if (_array[_sequence] != NULL) {
				_array[_sequence]->Blit_From(Rect(0, 0, rect.Width, rect.Height), *VisibleSurface, rect);
			}
			_sequence++;

		} else {
			Debug_MotionCapture = false;

			DSurface temp_page(rect.Width, rect.Height);

			for (int index = 0; index < _sequence; index++) {
				char filename[30];
				sprintf(filename, "cap%04d.pcx", index);
				CCFileClass file(filename);
				temp_page.Blit_From(*_array[index], false, true);
				Write_PCX_File(file, temp_page, & GamePalette);
			}

			_sequence = 0;
		}
	}
}


/// <summary>
/// Handles the game losing the input focus.
/// This routine parks the main loop while another application holds the focus, pumping
/// the Windows message queue so that the game can be restored. A network game cannot
/// afford to stall, so it pumps the queue once and lets play carry on regardless, and
/// the SimulateWhileUnfocused option asks for the same of a solo or skirmish game.
/// </summary>
static void Check_For_Focus_Loss(void)
{
	bool parks = (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH) && !Options.SimulateWhileUnfocused;

	while (!GameInFocus) {
		// A running game already sleeps in Sync_Delay, so a pause here would only slow it.
		if (!parks) {
			Windows_Message_Handler();
			break;
		}
		Sleep(10);
		Windows_Message_Handler();
		Redraw_Map_After_Device_Restart();
	}
}


static void Clear_Match_Outcome(void)
{
	PlayerWins = false;
	PlayerLoses = false;
	PlayerRestarts = false;
	PlayerAborts = false;

	// The map gets no word of a button let go after the match, so the press ends here.
	Map.Abort_Drag_Select();
}


static void Finish_Decided_Game(void)
{
	Unlock_Scenario_Input();

	if (Session.Type == GAME_INTERNET && !GameStatisticsPacketSent) {
		if (WestwoodOnline_Tournament) {
			Session.SawGameCompletion = true;
		}
		Register_Game_End_Time();
		Send_Statistics_Packet();
	}

	// In a campaign a loss set in the same frame as a win decides the game. gamemd's
	// ProcessPendingGameEnd (0x55CFD0) takes the win in every mode, so a network game does too.
	bool const won = PlayerWins && (!PlayerLoses || Session.Type != GAME_NORMAL);
	Clear_Match_Outcome();
	if (won) {
		Do_Win();
	} else {
		Do_Lose();
	}
}


/// <summary>
/// The frame rate a network game is held to, or zero for no limit.
/// </summary>
static int Target_Frame_Rate(void)
{
	// A recording is played back as fast as possible.
	return(Session.Play ? 0 : Session.DesiredFrameRate);
}

// Nanoseconds an autotest adds to every network game frame.
static std::int64_t PacingExtra = 0;


void Pacing_Set_Extra(double milliseconds)
{
	PacingExtra = std::llround(milliseconds * 1e6);
}


// The game speed of a campaign or skirmish. With ClassicGameSpeeds a campaign has one speed.
static int Solo_Game_Speed(void)
{
	return(Session.Type == GAME_NORMAL && Options.ClassicGameSpeeds ? NetTiming::CAMPAIGN_GAME_SPEED : Options.GameSpeed);
}


/// <summary>
/// How long a game frame lasts at the game speed, or zero for no limit. A campaign or skirmish takes it from the game speed
/// in the network table, or with ClassicGameSpeeds from gamemd's solo table, where a campaign runs at one length.
/// </summary>
static NetTiming::FramePeriod Speed_Frame_Period(void)
{
	if (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH) {
		if (Rule != NULL && Rule->PhobosGeneral.IsCustomSpeed) {
			return(Rule->PhobosGeneral.Custom_Average_Period(Solo_Game_Speed()));
		}
		return(NetTiming::Solo_Frame_Period(Options.GameSpeed, Session.Type == GAME_NORMAL, Options.ClassicGameSpeeds));
	}
	return(NetTiming::Frame_Period_For_Rate(Target_Frame_Rate()));
}


/// <summary>
/// The length of a game frame at the game speed, in milliseconds, to show a number of frames as a time. Fast-forward does
/// not change it, and a speed without a limit counts as the fastest one with a limit.
/// </summary>
double Game_Frame_Milliseconds(void)
{
	double const rate = NetTiming::Frames_Per_Second(Speed_Frame_Period());
	return(1000.0 / (rate > 0.0 ? rate : NetTiming::Game_Speed_Frame_Rate(0)));
}


/// <summary>
/// How long the main loop holds a game frame, or zero for no limit.
/// </summary>
static NetTiming::FramePeriod Target_Frame_Period(void)
{
	if (Replay_Is_Playing() && (Replay_Is_Fast() || Replay_Is_Catching_Up() || AutoTest_Uncapped())) {
		return(NetTiming::FramePeriod());
	}
	if (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH) {
		// Fast-forward removes only the pacing; the work done in each tick is unchanged.
		if (Debug_Cheat_Active(DebugCheat::FAST_FORWARD) || AutoTest_Uncapped()) {
			return(NetTiming::FramePeriod());
		}
		if (Rule != NULL && Rule->PhobosGeneral.IsCustomSpeed) {
			return(Rule->PhobosGeneral.Custom_Frame_Period(Solo_Game_Speed(), Frame));
		}
		return(Speed_Frame_Period());
	}
	NetTiming::FramePeriod period = Speed_Frame_Period();
	period.Nanoseconds += (PacingExtra + Network_Even_Pacing_Wait() * 1000000LL) * period.Frames;
	return(period);
}

/// <summary>
/// The length of a game frame at the current target, in milliseconds, or zero for no limit.
/// </summary>
double Pacing_Target_Milliseconds(void)
{
	NetTiming::FramePeriod const period = Target_Frame_Period();
	return(period.Nanoseconds <= 0 ? 0.0 : period.Nanoseconds / 1e6 / period.Frames);
}


// Frame intervals an autotest asked to be counted.
static struct {
	bool Active = false;
	std::int64_t Last = 0;
	unsigned int Frames = 0;
	unsigned int Short = 0;
	double Sum = 0.0;
	double Max = 0.0;
} PaceProbe;


/// <summary>
/// Starts counting the game frame intervals and how many of them end more than 3 ms before the target length.
/// </summary>
void Pacing_Probe_Start(void)
{
	PaceProbe = {};
	PaceProbe.Active = true;
}


/// <summary>
/// Logs the counts since Pacing_Probe_Start. The "short" line holds only the count of frames that ended early,
/// which does not depend on how busy the machine is; the times are on a line of their own.
/// </summary>
void Pacing_Probe_Report(char const * name)
{
	DebugString("AUTOTEST paceprobe %s short frames %u\n", name, PaceProbe.Short);
	DebugString("AUTOTEST paceprobe-times %s frames %u mean %.2f ms max %.2f ms target %.2f ms\n", name, PaceProbe.Frames,
		PaceProbe.Frames > 0 ? PaceProbe.Sum / PaceProbe.Frames : 0.0, PaceProbe.Max, Pacing_Target_Milliseconds());
	PaceProbe.Active = false;
}


static void Note_Pacing_Probe(void)
{
	if (!PaceProbe.Active) {
		return;
	}
	std::int64_t const now = Monotonic_Nanoseconds();
	if (PaceProbe.Last != 0) {
		double const interval = (now - PaceProbe.Last) / 1e6;
		double const target = Pacing_Target_Milliseconds();
		PaceProbe.Frames++;
		PaceProbe.Sum += interval;
		PaceProbe.Max = std::max(PaceProbe.Max, interval);
		if (target > 0.0 && interval < target - 3.0) {
			PaceProbe.Short++;
		}
	}
	PaceProbe.Last = now;
}

// Recent time a view redraw took, in milliseconds, averaged over the last few draws.
static double RenderCost = 0.0;


/// <summary>
/// With the Perf lines on, logs once a second how evenly the game frames ended and how much processor time
/// the process used. Call it as each game frame ends.
/// </summary>
static void Log_Tick_Intervals(void)
{
	static NetTiming::IntervalStats intervals;
	static std::int64_t last_tick = 0;
	static std::int64_t window_start = 0;
	static std::uint64_t window_cpu = 0;

	if (!Perf_Has_User(PERF_USER_LOG)) {
		last_tick = 0;
		return;
	}

	std::int64_t const now = Monotonic_Nanoseconds();
	if (last_tick != 0) {
		intervals.Add((now - last_tick) / 1e6);
	}
	last_tick = now;

	if (window_start == 0) {
		window_start = now;
		window_cpu = Process_Cpu_Microseconds();
	} else if (now - window_start >= 1000000000) {
		std::uint64_t const cpu = Process_Cpu_Microseconds();
		NetTiming::IntervalStats::Summary const sum = intervals.Take();
		DebugString("Pacing: %u ticks in %.1f ms, interval ms min/mean/max/sd %.3f/%.3f/%.3f/%.3f, cpu %.1f ms\n",
			sum.Count, (now - window_start) / 1e6, sum.Min, sum.Mean, sum.Max, sum.Deviation, (cpu - window_cpu) / 1e3);
		window_start = now;
		window_cpu = cpu;
	}
}


static void Note_Render_Cost(double took)
{
	RenderCost = (RenderCost * 3 + took) / 4;
}


// A solo or skirmish frame ends at a deadline on the nanosecond clock; a fixed-wait network frame is timed by FrameTimer.
static bool FineFrame = false;
static std::int64_t FineDeadline = 0;


/// <summary>
/// The milliseconds left before the current game frame ends, zero or less once it is over.
/// </summary>
static double Frame_Time_Left(void)
{
	return(FineFrame ? (FineDeadline - Monotonic_Nanoseconds()) / 1e6 : (double)FrameTimer());
}


// The time that was left in the frame when its logic ended, over which moving objects are drawn along their move.
static double RenderPeriod = 1.0;


static double Render_Progress(void)
{
	return(std::clamp(1.0 - Frame_Time_Left() / RenderPeriod, 0.0, 1.0));
}


/// <summary>
/// Draws the map while the frame waits for the other players. The frame's logic has run but the frame is not counted yet,
/// so moving objects are drawn as far along their move as Sync_Delay goes on from.
/// </summary>
void Render_While_Waiting(void)
{
	if (Options.Render_Frame_Rate() > 0) {
		RenderBlend = Render_Progress();
		RenderFrameLead = 1;
	}
	Map.Render();
	RenderBlend = 1.0;
	RenderFrameLead = 0;
}


/// <summary>
/// Gives the processor back until the time given on the nanosecond clock, or until the frame ends if that is sooner.
/// Out of focus nothing is drawn, so the wait is a millisecond sleep.
/// </summary>
static void Wait_Within_Frame(std::int64_t until)
{
	PerfScope wait_scope(PERF_FRAME_WAIT);
	if (!GameInFocus) {
		Sleep(1);
	} else if (FineFrame) {
		Fine_Wait_Until(std::min(until, FineDeadline));
	} else {
		Sleep(0);
	}
}


// Off while a test plays this machine in another rounding mode.
static bool RoundingKept = true;


static void Log_Rounding_Mode(void)
{
	static unsigned int LastX87 = 0;
	static unsigned int LastSse = 0;
	static bool Started = false;

	unsigned int x87 = 0;
	_controlfp_s(&x87, 0, 0);
	unsigned int const sse = static_cast<unsigned int>(_mm_getcsr());
	unsigned int const x87_bits = x87 & (_MCW_RC | _MCW_PC | _MCW_DN);
	unsigned int const sse_bits = sse & 0xE040;
	if (!Started || Frame <= 0) {
		Started = true;
		LastX87 = x87_bits;
		LastSse = sse_bits;
		DebugString("Rounding mode at frame %d: x87 %08x, MXCSR %08x (%s)\n", Frame, x87, sse,
			(x87 & _MCW_RC) == _RC_CHOP ? "toward zero" : (x87 & _MCW_RC) == _RC_NEAR ? "nearest" : "other");
		return;
	}
	if (x87_bits == LastX87 && sse_bits == LastSse) {
		return;
	}
	DebugString("Rounding mode changed at frame %d to x87 %08x, MXCSR %08x\n", Frame, x87, sse);
	LastX87 = x87_bits;
	LastSse = sse_bits;
}


/// <summary>
/// Puts the game thread back to rounding toward zero, which every sum of the simulation's floats depends on. The
/// mode in force on the first game frame is logged, and a frame that found another mode than the last one logged is
/// logged too, so a driver, an overlay or a plug-in that changes it shows up in the debug log.
/// </summary>
static void Keep_Rounding_Mode(void)
{
	Log_Rounding_Mode();
	if (RoundingKept) {
		unsigned int ignored = 0;
		_controlfp_s(&ignored, _RC_CHOP | _DN_SAVE, _MCW_RC | _MCW_DN);
	}
}


/// <summary>
/// Sets the game thread's rounding mode for the rest of the run, so a test can play one machine in a different
/// mode from the others. "near", "chop", "up" and "down" name the modes. "drift" sets nearest once and leaves the
/// frame to put the mode back, as it does when a driver changes it.
/// </summary>
void Rounding_Test_Set(char const * mode)
{
	RoundingKept = std::strcmp(mode, "drift") == 0;
	unsigned int bits = _RC_NEAR;
	if (std::strcmp(mode, "chop") == 0) {
		bits = _RC_CHOP;
	} else if (std::strcmp(mode, "up") == 0) {
		bits = _RC_UP;
	} else if (std::strcmp(mode, "down") == 0) {
		bits = _RC_DOWN;
	}
	unsigned int ignored = 0;
	_controlfp_s(&ignored, bits, _MCW_RC);
}


// How often the view is drawn while a replay skips ahead or catches up with its match, in nanoseconds.
static constexpr std::int64_t CATCH_UP_DRAW_INTERVAL = 100000000;
static std::int64_t LastViewDrawn = 0;


/// <summary>
/// Whether this pass draws the view and brings the interface's documents up to date. While a replay skips ahead or catches up
/// with its match, few passes do, because the match itself needs the time.
/// </summary>
static bool Is_View_Due(void)
{
	return(!Replay_Is_Catching_Up() || Monotonic_Nanoseconds() - LastViewDrawn >= CATCH_UP_DRAW_INTERVAL);
}


static void Process_Player_Input(void)
{
	if (Is_View_Due()) {
		PerfScope ui_scope(PERF_FRAME_UI);
		UIShell.Tick();
	}

	PerfScope input_scope(PERF_FRAME_INPUT);
	KeyNumType input;
	int x;
	int y;
	Map.Input(input, x, y);
	Hotkey_Poll();
	if (input) {
		Keyboard_Process(input);
	}
}


static void Render_Match_View(void)
{
	Update_Fogged_Objects();
	if (!AgentBridge_Skip_Render() && !AutoTest_Skip_Render()) {
		if (!Is_View_Due()) {
			return;
		}
		std::int64_t const render_start = Monotonic_Nanoseconds();
		LastViewDrawn = render_start;
		Map.Render();
		Note_Render_Cost((Monotonic_Nanoseconds() - render_start) / 1e6);
	}
}


/***********************************************************************************************
 * Main_Loop -- This is the main game loop (as a single loop).                                 *
 *                                                                                             *
 *    This function will perform one game loop.                                                *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; Should the game end?                                                         *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   10/01/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
bool Main_Loop(void)
{
	//Mono_Set_Cursor(0,0);

	// Each game frame beats, so a skirmish frame counts even when no message pump runs during it.
	Hang_Watchdog_Beat();

	if (!GameActive) {return(!GameActive);}

	if ((PlayerWins || PlayerLoses) && !Replay_Is_Held_At_End()) {
		if (UIShell.Screen_Shown()) {
			return(true);
		}
		Finish_Decided_Game();
		return(!GameActive);
	}

	/*
	**	Call the focus loss handler
	*/
	Check_For_Focus_Loss();

	/*
	**	A trigger can freeze the game for a while. The view is kept drawn and the messages
	**	pumped, but nothing in the scenario moves on.
	*/
	if (Is_Game_Held()) {
		Call_Back();
		if (GameInFocus) {
			Map.Render();
		}
		Sleep(10);
		return(!GameActive);
	}

	/*
	**	Between two steps of the stepping mode the view and the interface work on, and orders wait for the next frame.
	*/
	if (Is_Frame_Step_Waiting()) {
		Call_Back();
		if (GameInFocus) {
			Process_Player_Input();
			Apply_Pending_View_Zoom();
			Map.Render();
		}
		Sleep(10);
		return(!GameActive);
	}

	/*
	**	A script waiting for a window capture runs no frame until the capture is written.
	*/
	if (AutoTest_Capture_Hold()) {
		return(!GameActive);
	}

	/*
	**	A paused replay keeps the view drawn and answers the keys and the mouse, so that it can be
	**	resumed, but runs no frame. A match watched live does the same while its next frame is on the way.
	*/
	bool const live_ready = Replay_Serve_Playback();
	if (Replay_Is_Paused() || !live_ready) {
		Replay_Serve_Watcher();
		Call_Back();
		if (SpecialDialog == SDLG_NONE && GameInFocus) {
			Process_Player_Input();
			Apply_Pending_View_Zoom();
			Map.Render();
		} else {
			Hotkey_Reset_Pending();
		}
		Sleep(10);
		return(!GameActive);
	}

	/*
	**	Sync-bug trapping code
	*/
	if (Frame >= Session.TrapFrame) {
		Session.Trap_Object();
	}

	//
	// Initialize our AI processing timer
	//
	Session.ProcessTimer = timeGetTime();/// TickCount;

	if (Session.TrapCheckHeap) {
		Debug_Trap_Check_Heap = true;
	}

#ifdef _DEBUG

	/*
	**	Update the running status debug display.
	*/
	Self_Regulate();
#endif

	BStart(BENCH_GAME_FRAME);

	/*
	**	If there is no theme playing, but it looks like one is required, then start one
	**	playing. This is usually the symptom of there being no transition score.
	*/
	if (AudioEngine.Is_Available() && Theme.What_Is_Playing() == THEME_NONE) {
		Theme.Queue_Song(THEME_PICK_ANOTHER);
	}

	/*
	**	Setup the timer so that the Main_Loop function processes at the correct rate.
	*/
	static NetTiming::FrameDeadline deadline;
	double frame_length = Pacing_Target_Milliseconds();
	if (Session.Has_Peers() && !Session.NetworkTimingAdaptive) {
		// gamemd arms each network frame for 1000 / rate whole milliseconds. Online games (mode 4) add 10 ms per pacing threshold.
		NetTiming::Milliseconds wait = NetTiming::Gamemd_Frame_Wait(Target_Frame_Rate());
		if (Session.Type == GAME_INTERNET) {
			wait += NetTiming::Gamemd_Local_Pacing(Session.MaxAhead, Session.NetworkPeerLag);
		}
		wait += static_cast<NetTiming::Milliseconds>(PacingExtra / 1000000) + Network_Even_Pacing_Wait();
		FrameTimer = wait;
		frame_length = wait;
		FineFrame = false;
	} else {
		FineDeadline = deadline.Arm(Monotonic_Nanoseconds(), Target_Frame_Period());
		FineFrame = true;
	}

	/*
	**	Update the display, unless we're inside a dialog.
	*/
	if (!Session.Play) {
		if (SpecialDialog == SDLG_NONE && GameInFocus) {
			Process_Player_Input();
			if ((Frame & 7) == 7 && Session.Type == GAME_INTERNET && Session.Has_Peers()) {
				Ipx.Store_Stats();
			}
			Apply_Pending_View_Zoom();
			Render_Match_View();
		} else {
			Hotkey_Reset_Pending();
			if (Options.LiveMenuBackground && GameInFocus && UIShell.Screen_Shown()) {
				Render_Match_View();
			}
		}
	}

	drag_select_aborted = false;

	/*
	**	Save map's position & selected objects, if we're recording the game.
	*/
	if (Session.Record || Session.Play) {
		Do_Record_Playback();
	}

	/*
	**	Sort the map's ground layer by y-coordinate value.  This is done
	**	outside the IsToRedraw check, for the purposes of game sync'ing
	**	between machines; this way, all machines will sort the Map's
	**	layer in the same way, and any processing done that's based on
	**	the order of this layer will remain in sync.
	*/
	DisplayClass::Layer[LAYER_GROUND].Sort();

	Remember_Render_Coords();

	Memory_Fill_Free_Stack();
	Keep_Rounding_Mode();

	/*
	**	AI logic operations are performed here.
	*/
	// A draw made while the frame runs, as a dialog's is, fills the scene from the objects as they then stand.
	RenderScene_Invalidate();
	{
		PerfScope logic_scope(PERF_FRAME_LOGIC);
		Sync_Enter_Frame_Logic();
		Restore_Off_Map_Cell_Location();
		Logic.AI();
	}
	RenderPeriod = std::max(Frame_Time_Left(), 1.0);
	AutoTest_Frame();

	/*
	**	Manage the inter-player message list.  If Manage() returns true, it means
	**	a message has expired & been removed, and the entire map must be updated.
	*/
	Session.Messages.Manage();
	Message_Board_Service();

	//
	// Measure how long it took to process the AI
	//
	Session.ProcessTicks += std::min<int>(1000, (timeGetTime() - Session.ProcessTimer)); // (TickCount - Session.ProcessTimer)
	Session.ProcessFrames++;

	/*
	**	Process all commands that are ready to be processed.
	*/
	{
		PerfScope queue_scope(PERF_FRAME_QUEUE);
		Camera_Send_Moves();
		Queue_AI();
	}
	Remember_Off_Map_Cell_Location();
	Chrono_Screen_Effect_AI();
	Sync_Leave_Frame_Logic();
	RenderScene_Fill();

	{
		PerfScope service_scope(PERF_FRAME_SERVICE);
		Call_Back();
	}

	bool done = false;
	if (Cinematic_Active()) {
		// A cinematic only plays: the map's own win or lose, or Esc or a click, ends it with no result.
		if (Cinematic_End_Requested() || PlayerWins || PlayerLoses || PlayerRestarts || PlayerAborts) {
			Clear_Match_Outcome();
			Do_Cinematic_End();
			done = true;
		} else if (!Scen->IsInputLocked) {
			Lock_Scenario_Input();
		}
	} else if (((PlayerWins || PlayerLoses) && !Replay_Is_Held_At_End()) || PlayerRestarts || PlayerAborts) {
		if (PlayerWins || PlayerLoses) {
			if (UIShell.Screen_Shown()) {
				BEnd(BENCH_GAME_FRAME);
				return(true);
			}
			Finish_Decided_Game();
			done = true;
		} else {
			Unlock_Scenario_Input();
		}
	}

	if (!done) {
		if (Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH && TournamentTime > 0 && TournamentTimer == 0) {
			if (Single_Score_Presentation(PlayerPtr)) {
				PlayerPtr->Flag_To_Win("tournament time ran out");
			} else {
				PlayerPtr->Flag_To_Lose("tournament time ran out");
			}
		}

		if (PlayerRestarts) {
			Clear_Match_Outcome();
			Do_Restart();
			done = true;
		} else if (PlayerAborts) {
			Clear_Match_Outcome();
			Do_Abort();
			done = true;
		}
	}

	if (!done) {
		/*
		**	The frame logic has been completed. Increment the frame
		**	counter.
		*/
		Frame++;

#ifdef _DEBUG
		/*
		**	Is there a memory trasher altering the map??
		*/
		if (Debug_Check_Map) {
			if (!Map.Validate()) {
				if (WWMessageBox().Process (TXT_MAP_ERROR, TXT_STOP, TXT_CONTINUE)==0) {
					GameActive = 0;
				}
				Map.Validate();		// give debugger a chance to catch it
			}
		}
#endif

		// A paced frame lasts as long as a replay's snapshot needs, and moving objects are drawn along their move over that time.
		if (FineFrame && Target_Frame_Period().Nanoseconds > 0) {
			std::int64_t const extra = Replay_Begin_Snapshot((std::int64_t)(Frame_Time_Left() * 1e6));
			FineDeadline += extra;
			RenderPeriod += extra / 1e6;
		}
		Sync_Delay();
		Replay_Finish_Snapshot();
		Perf_Frame_End();
		Process_Deferred_Deletion();
		std::int64_t const save_start = Monotonic_Nanoseconds();
		SaveManager.Service();
		Slow_Frame_End(Frame - 1, frame_length, (Monotonic_Nanoseconds() - save_start) / 1e6);
	}

	BEnd(BENCH_GAME_FRAME);

	return(!GameActive);
}


/// <summary>
/// Records where each moving object stands before a logic frame, so that drawing between frames can
/// blend from there toward its new place. Nothing is recorded unless the render frame rate is above zero.
/// </summary>
void Remember_Render_Coords(void)
{
	if (Options.Render_Frame_Rate() > 0) {
		for (int index = 0; index < Feet.Count(); index++) {
			// An object off the map has no position to blend from when it is placed again.
			Feet[index]->RenderPrevCoord = Feet[index]->IsInLimbo ? COORD_NONE : Feet[index]->Render_Coord();
		}
		for (int index = 0; index < Bullets.Count(); index++) {
			Bullets[index]->RenderPrevCoord = Bullets[index]->IsInLimbo ? COORD_NONE : Bullets[index]->Render_Coord();
		}
	}
}


void Ingame_Menu_Dialog(void);

/***********************************************************************************************
 * Keyboard_Process -- Processes the tactical map input codes.                                 *
 *                                                                                             *
 *    This routine is used to process the input codes while the player                         *
 *    has the tactical map displayed. It handles all the keys that                             *
 *    are appropriate to that mode.                                                            *
 *                                                                                             *
 * INPUT:   input -- Input code as returned from Input_Num().                                  *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/21/1992 JLB : Created.                                                                 *
 *   07/04/1995 JLB : Handles team and map control hotkeys.                                    *
 *=============================================================================================*/
void Keyboard_Process(KeyNumType & input)
{
	/*
	**	Don't do anything if there is not keyboard event.
	*/
	if (input == KN_NONE) {
		return;
	}

	// While input is locked, gamemd drops every key except Esc (Buffer_Put_Key, 0x0054f200).
	// Esc still queues the options screen. A release still ends a hold started before the lock.
	if (Scen != NULL && Scen->IsInputLocked) {
		KeyNumType const unmodified = KeyNumType(input & ~(WWKEY_SHIFT_BIT|WWKEY_ALT_BIT|WWKEY_CTRL_BIT|WWKEY_VK_BIT|WWKEY_RLS_BIT));
		if ((input & WWKEY_RLS_BIT) != 0) {
			const CommandClass * released = HotkeyCommands[KeyNumType(input & ~WWKEY_RLS_BIT)];
			if (released != NULL) {
				released->Release();
			}
		} else if (unmodified == KN_ESC) {
			if (Cinematic_Active()) {
				Cinematic_Request_End();
			} else {
				Queue_Options();
			}
		} else {
			Hotkey_Run_Locked(input);
		}
		return;
	}

	/*
	**	For network, process user input for inter-player messages.
	*/
	KeyNumType const received = input;
	Message_Input(input);

	// A message line takes every key, but a key let go while it is open still ends its hold.
	if ((received & WWKEY_RLS_BIT) != 0 && input == KN_NONE) {
		KeyNumType const pressed = KeyNumType(received & ~WWKEY_RLS_BIT);
		const CommandClass * released = HotkeyCommands[pressed];
		if (released != NULL) {
			released->Release();
		}
		Hotkey_Release(pressed);
		return;
	}

	// Escape ends the debug console's placing before the options screen gets it.
	if (input == KN_ESC && Debug_Spawn_Cancel()) {
		input = KN_NONE;
		return;
	}

	/*
	**	The VK_BIT must be stripped from the "plain" value of the key so that a comparison to
	**	KN_1, for example, will yield TRUE if in fact the "1" key was pressed.
	*/
	KeyNumType plain = KeyNumType(input & ~(WWKEY_SHIFT_BIT|WWKEY_ALT_BIT|WWKEY_CTRL_BIT|WWKEY_VK_BIT));
	KeyNumType key = KeyNumType(input /*& ~WWKEY_VK_BIT*/);

	/*
	**	A key release goes to the command its key is bound to, so a command can end a hold.
	*/
	if ((input & WWKEY_RLS_BIT) != 0) {
		const CommandClass * released = HotkeyCommands[KeyNumType(input & ~WWKEY_RLS_BIT)];
		if (released != NULL) {
			released->Release();
		}
	}

	if ((input & WWKEY_RLS_BIT) != 0) {

		const CommandClass * cmd = HotkeyCommands[key];
		if (cmd != NULL) {
			cmd->Execute();
		}

		// A release also completes a hold or a tap of the key's other bindings.
		Hotkey_Release(input & ~WWKEY_RLS_BIT);

	} else if (Hotkey_Grid_Press(key)) {

		// The grid build modifier is held, so the grid key starts a sidebar cameo and runs no binding.

	} else if (Hotkey_Route(key)) {

		// The binding ran through the trigger timing, which may hold a press until its window ends.

	} else {

		/*
		**	Brings up the options dialog box.
		*/
		if (plain == KN_SPACE || plain == KN_ESC) {
			Queue_Options();
		}

		/*
		**	Toggles the map zoom mode similarly to pressing the map button.
		*/
		if (plain == KN_TAB) {
			Map.Zoom_Mode_Control();
		}

#ifdef _DEBUG
		if (Debug_Flag) {
			switch (int(input)) {
				case int(int(KN_M) | int(KN_SHIFT_BIT)):
				case int(int(KN_M) | int(KN_ALT_BIT)):
				case int(int(KN_M) | int(KN_CTRL_BIT)):
					for (int h = 0; h < Houses.Count(); h++) {
						Houses[h]->Refund_Money(10000);
					}
					break;

				default:
					break;
			}
		}

		if (Debug_Playtest && input == (KN_W|KN_ALT_BIT)) {
			PlayerPtr->Blockage = false;
			PlayerPtr->Flag_To_Win("debug key");
		}

		if ((Debug_Flag || Debug_Playtest) && plain == KN_F4) {
			if (Session.Type == GAME_NORMAL) {
				Debug_Unshroud = (Debug_Unshroud == false);
				Map.Flag_To_Redraw(GS_REDRAW_ALL);
			}
		}

		if (Debug_Flag && input == KN_SLASH) {
			if (Session.Type != GAME_NORMAL) {
				SpecialDialog = SDLG_SPECIAL;
				input = KN_NONE;
			} else {
				Ingame_Menu_Dialog();
			}
		}

		if (input != 0 && Debug_Flag && input && (input & KN_RLSE_BIT) == 0) {
			Debug_Key(input);
		}
#endif

	}
}


/// <summary>
/// Waits out the rest of the frame the main loop armed, taking input and redrawing the view
/// while there is time.
/// </summary>
void Sync_Delay(void)
{
	/*
	**	Accumulate the number of 'spare' ticks that are frittered away here.
	*/
	SpareTicks += (int)std::max(Frame_Time_Left(), 0.0);

	if (AutoTest_Film_Frame()) {
		Call_Back();
		return;
	}

	// With RenderFrameRate set, the wait is filled with redraws at that rate, each drawing moving
	// objects further along their move from the previous game frame.
	int const render_frame_rate = Options.Render_Frame_Rate();
	if (render_frame_rate > 0 && !Session.Play) {
		static unsigned int stat_start = timeGetTime();
		static unsigned int stat_frames = 0;
		static unsigned int stat_draws = 0;
		static unsigned int stat_wait = 0;
		stat_frames++;
		stat_wait += (unsigned int)std::max(Frame_Time_Left(), 0.0);
		std::int64_t const spacing = 1000000000 / render_frame_rate;
		std::int64_t next_draw = Monotonic_Nanoseconds();
		bool skipped_slot = false;
		while (Frame_Time_Left() > 0) {
			Call_Back();
			std::int64_t wake = 0;
			if (SpecialDialog == SDLG_NONE && GameInFocus == true) {
				std::int64_t const now = Monotonic_Nanoseconds();
				double const left = Frame_Time_Left();
				// A draw is skipped when less time is left before the next game frame than recent draws took, so drawing never slows the game.
				if (now >= next_draw && left > RenderCost) {
					skipped_slot = false;
					// Draws keep their spacing on the clock; a draw that ran long does not push the later ones back.
					next_draw = std::max(next_draw + spacing, now);
					KeyNumType input = KN_NONE;
					int x, y;
					Map.Input(input, x, y);
					Keyboard_Process(input);
					TacticalMap->AI();
					RenderBlend = Render_Progress();
					Map.Render();
					RenderBlend = 1.0;
					Note_Render_Cost((Monotonic_Nanoseconds() - now) / 1e6);
					stat_draws++;
					wake = next_draw;
				} else if (now >= next_draw) {
					if (!skipped_slot) {
						skipped_slot = true;
						Perf_Count(PERF_COUNT_DRAWS_SKIPPED);
					}
					wake = FineDeadline;
				} else {
					wake = next_draw;
				}
			} else {
				UI_Serve_Screen();
				wake = Monotonic_Nanoseconds() + 1000000;
			}
			Replay_Collect_Snapshot(FineDeadline);
			Wait_Within_Frame(wake);
		}
		RenderBlend = 1.0;

		unsigned int const stat_now = timeGetTime();
		if (stat_now - stat_start >= 1000) {
			DebugString("Render: %u game frames, %u extra draws, %u presents, %u ms waiting in the last %u ms, %u shifted draws\n",
				stat_frames, stat_draws, Video_Presents_Per_Second(), stat_wait, stat_now - stat_start, RenderBlendShifts);
			Backend_Log_Resource_Counts("game");
			RenderBlendShifts = 0;
			stat_start = stat_now;
			stat_frames = 0;
			stat_draws = 0;
			stat_wait = 0;
		}
	}

	while (Frame_Time_Left() > 0) {
		Call_Back();
		std::int64_t wake = FineDeadline;
		if (SpecialDialog == SDLG_NONE && GameInFocus == true) {
			if (Frame_Time_Left() > 10) {
				KeyNumType input = KN_NONE;
				int x, y;
				Map.Input(input, x, y);
				Keyboard_Process(input);
				TacticalMap->AI();
				Map.Render();
				// Drawing again at once is what fills the early part of the frame.
				wake = 0;
			}
			if (Frame_Time_Left() <= 0) {
				break;
			}
		} else {
			UI_Serve_Screen();
		}

		Replay_Collect_Snapshot(FineDeadline);
		Wait_Within_Frame(wake);
	}

	// The frame count is taken over 960 ms, as gamemd.exe's 60 SystemTimer units, and feeds the detail gate.
	static CDTimerClass<MillisecondSystemTimerClass> fps_timer;
	if (!fps_timer) {
		LastFramesPerSecond = FramesThisSecond;
		FramesThisSecond = 0;
		fps_timer = 960;
	}

	// The shown rate is timed between frame ends over at least a real second, so a steady 60 reads 60.
	static unsigned int tick_window_start = timeGetTime();
	static unsigned int tick_window_frames = TotalFrames;
	unsigned int const tick_now = timeGetTime();
	unsigned int const tick_elapsed = tick_now - tick_window_start;
	if (tick_elapsed >= 1000) {
		GameTicksPerSecond = ((TotalFrames - tick_window_frames) * 1000 + tick_elapsed / 2) / tick_elapsed;
		tick_window_start = tick_now;
		tick_window_frames = TotalFrames;
	}

	static CDTimerClass<MillisecondSystemTimerClass> second_timer;
	if (!second_timer) {
		SecondsPassed++;
		if (TotalFrames > 0x7FFFFFFF) {
			TotalFrames = 0;
			SecondsPassed = 0;
		}
		second_timer = 1000;
	}

	Note_Pacing_Probe();
	Log_Tick_Intervals();
}


/***********************************************************************************************
 * Message_Input -- allows inter-player message input processing                               *
 *                                                                                             *
 * INPUT:                                                                                      *
 *      input      key value                                                                   *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *      none.                                                                                  *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *      none.                                                                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   05/22/1995 BRR : Created.                                                                 *
 *=============================================================================================*/
//#pragma off (unreferenced)
void Message_Input(KeyNumType &input)
{
	int rc;
	KeyNumType copy_input;

	/*
	**	Check keyboard input for a request to send a message.
	**	The 'to' argument for Add_Edit is prefixed to the message buffer; the
	**	message buffer is big enough for the 'to' field plus MAX_MESSAGE_LENGTH.
	**	To send the message, calling Get_Edit_Buf retrieves the buffer minus the
	**	'to' portion.  At the other end, the buffer allocated to display the
	**	message must be MAX_MESSAGE_LENGTH plus the size of "From: xxx (house)".
	*/
	if (Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH && input >= KN_F1 && input < (KN_F1 + CHAT_HOTKEY_COUNT) && !Session.Messages.Is_Edit()) {
		if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
			/*
			**	For a network game:
			**	F1-F7 = "To <name> (house):" (only allowed if we're not in ObiWan mode)
			**	F8 = "To All:"
			*/
			if (input==(KN_F1 + CHAT_HOTKEY_COUNT - 1)) {
				Chat_Begin(ChatScopeType::Everyone);
			} else if ((input - KN_F1) < Ipx.Num_Connections()) {
				Chat_Begin(ChatScopeType::Player, Ipx.Connection_ID(input - KN_F1));
			}
		}
	}

	/*
	**	Process message-system input; send the message out if RETURN is hit.
	*/
	copy_input = input;
	bool const beacon_text = Beacon_Text_Editing();
	rc = Session.Messages.Input(input);

	/*
	**	If a single character has been added to an edit buffer, update the display.
	*/
	if (rc == 1) {
		Map.Flag_To_Redraw();
	}

	/*
	**	If backspace was hit, redraw the map.  If the edit message was removed,
	**	the map must be force-drawn, since it won't be able to compute the
	**	cells to redraw; otherwise, let the map compute the cells to redraw,
	**	by not force-drawing it, but just setting the IsToRedraw bit.
	*/
	if (rc==2) {
		if (copy_input==KN_ESC) {
			Map.Flag_To_Redraw_Kept_Map();
		} else {
			Map.Flag_To_Redraw();
		}
	}

	/*
	**	A beacon message goes to its beacon's event rather than to the chat.
	*/
	if (beacon_text) {
		if (rc == 3) {
			Beacon_Text_Send(Session.Messages.Get_Edit_Buf());
		} else if (rc == 4) {
			Beacon_Text_Send(Session.Messages.Get_Overflow_Buf());
			Session.Messages.Clear_Overflow_Buf();
		}
		Beacon_Text_Sync();
		if (rc == 3 || rc == 4) {
			Map.Flag_To_Redraw(GS_REDRAW_ALL);
		}
	}

	/*
	**	Send a message
	*/
	bool const is_alone = (Session.Type == GAME_NORMAL || Session.Type == GAME_SKIRMISH) && Rule->InterfaceKeys.General.IsChatAlone;
	if (!beacon_text && (rc==3 || rc==4) && (is_alone || (Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH))) {
		if (is_alone || Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
			if (rc==3) {
				Chat_Send(Session.Messages.Get_Edit_Buf());
			} else {
				Chat_Send(Session.Messages.Get_Overflow_Buf());
				Session.Messages.Clear_Overflow_Buf();
			}
		}

		/*
		**	Tell the map to completely update itself, since a message is now missing.
		*/
		Map.Flag_To_Redraw_Kept_Map();
	}
}
//#pragma on (unreferenced)


/// <summary>
/// Draws the network statistics overlay.
/// This routine prints the frame counter, frame rate, latency and processing figures
/// across the bottom of the screen, and then lets the connection manager add its own
/// per-connection display. It draws only in an IPX or Internet game, and only while
/// Session.DrawMPDebugStats is set; the MultiplayerDebug command toggles that flag.
/// </summary>
void Multiplayer_Debug_Print(void)
{
	if (Session.Type != GAME_IPX && Session.Type != GAME_INTERNET) {
		return;
	}

	int const top = LogicalSurface->Get_Height() - 80;
	LogicalSurface->Fill_Rect(Rect(0, top, LogicalSurface->Get_Width(), 80), 0);

	char buffer[256];

	sprintf(buffer, "Frame : %d", Frame);
	Fancy_Text_Print(buffer, *LogicalSurface, LogicalSurface->Get_Rect(), Point2D(0, top + 2), Fetch_Scheme_By_Name("Grey"), 0, (TextPrintType)(TPF_EFNT | TPF_NOSHADOW));

	sprintf(buffer, "FPS : %d", LastFramesPerSecond);
	Fancy_Text_Print(buffer, *LogicalSurface, LogicalSurface->Get_Rect(), Point2D(0, top + 10), Fetch_Scheme_By_Name("Grey"), 0, (TextPrintType)(TPF_EFNT | TPF_NOSHADOW));

	sprintf(buffer, "MaxAhead : %d", Session.MaxAhead);
	Fancy_Text_Print(buffer, *LogicalSurface, LogicalSurface->Get_Rect(), Point2D(0, top + 18), Fetch_Scheme_By_Name("Grey"), 0, (TextPrintType)(TPF_EFNT | TPF_NOSHADOW));

	sprintf(buffer, "Resp Time : %d ms", (int)(Ipx.Response_Time() * TIMER_TICK_MILLISECONDS));
	Fancy_Text_Print(buffer, *LogicalSurface, LogicalSurface->Get_Rect(), Point2D(0, top + 26), Fetch_Scheme_By_Name("Grey"), 0, (TextPrintType)(TPF_EFNT | TPF_NOSHADOW));

	sprintf(buffer, "Req fps : %d", Session.DesiredFrameRate);
	Fancy_Text_Print(buffer, *LogicalSurface, LogicalSurface->Get_Rect(), Point2D(0, top + 34), Fetch_Scheme_By_Name("Grey"), 0, (TextPrintType)(TPF_EFNT | TPF_NOSHADOW));

	sprintf(buffer, "Process : %d", Session.Players[0]->Player.ProcessTime);
	Fancy_Text_Print(buffer, *LogicalSurface, LogicalSurface->Get_Rect(), Point2D(0, top + 42), Fetch_Scheme_By_Name("Grey"), 0, (TextPrintType)(TPF_EFNT | TPF_NOSHADOW));

	Ipx.Multiplayer_Debug_Print(top);
}


/***********************************************************************************************
 * Do_Record_Playback -- handles saving/loading map pos & current object                       *
 *                                                                                             *
 * INPUT:                                                                                      *
 *      none.                                                                                  *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *      none.                                                                                  *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *      none.                                                                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   08/15/1995 BRR : Created.                                                                 *
 *=============================================================================================*/
static void Do_Record_Playback(void)
{
	int count;
	int tgt;
	int i;
	Point2D coord;
	ObjectClass * obj;
	unsigned int sum;
	unsigned int sum2;
	unsigned int ltgt;

	/*
	**	Record a game
	*/
	if (Session.Record) {

		/*
		**	Save the map's location
		*/
		coord = TacticalMap->Get_Tactical_Position();
		Session.RecordFile.Write(&coord, sizeof(coord));

		/*
		**	Save the current object list count
		*/
		count = CurrentObject.Count();
		Session.RecordFile.Write(&count, sizeof(count));

		/*
		**	Save a CRC of the selected-object list.
		*/
		sum = 0;
		for (i = 0; i < count; i++) {
			ltgt = TargetClass(CurrentObject[i]).Encode();
			sum += ltgt;
		}
		Session.RecordFile.Write (&sum, sizeof(sum));

		/*
		**	Save all selected objects.
		*/
		for (i = 0; i < count; i++) {
			tgt = TargetClass(CurrentObject[i]).Encode();
			Session.RecordFile.Write (&tgt, sizeof(tgt));
		}

		//
		// Save team-selection and formation events
		//
		Session.RecordFile.Write (&TeamEvent, sizeof(TeamEvent));
		Session.RecordFile.Write (&TeamNumber, sizeof(TeamNumber));
		TeamEvent = 0;
		TeamNumber = 0;
	}

	/*
	**	Play back a game ("attract" mode)
	*/
	if (Session.Play) {

		/*
		**	Read & set the map's location.
		*/
		if (Session.RecordFile.Read(&coord, sizeof(coord))==sizeof(coord)) {
			TacticalMap->Set_Tactical_Position(coord);
		}

		if (Session.RecordFile.Read(&count, sizeof(count))==sizeof(count)) {
			/*
			**	Compute a CRC of the current object-selection list.
			*/
			sum = 0;
			for (i = 0; i < CurrentObject.Count(); i++) {
				ltgt = TargetClass(CurrentObject[i]).Encode();
				sum += ltgt;
			}

			/*
			**	Load the CRC of the objects on disk; if it doesn't match, select
			**	all objects as they're loaded.
			*/
			Session.RecordFile.Read (&sum2, sizeof(sum2));
			if (sum2 != sum) {
				Unselect_All();
			}

			AllowVoice = true;

			for (i = 0; i < count; i++) {
				if (Session.RecordFile.Read (&tgt, sizeof(tgt))==sizeof(tgt)) {
					TargetClass tmp;
					tmp.Decode(tgt);
					obj = tmp.As_Object();
					if (obj && (sum2 != sum)) {
						obj->Select();
						AllowVoice = false;
					}
				}
			}

			AllowVoice = true;

		}

		//
		// Save team-selection and formation events
		//
		Session.RecordFile.Read (&TeamEvent, sizeof(TeamEvent));
		Session.RecordFile.Read (&TeamNumber, sizeof(TeamNumber));

		/*
		**	The map isn't drawn in playback mode, so draw it here.
		*/
		Map.Flag_To_Redraw();
		Map.Render();
	}
}

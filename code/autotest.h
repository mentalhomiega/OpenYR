/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <string>
#include <vector>

/*
**	Unattended test runs. With -AUTOTEST=<script>, the game keeps its window hidden, acts as
**	though it has focus, ignores the real mouse and keyboard, and plays the script's commands
**	at the game frames they name. It is a development aid with no counterpart in the original
**	game.
*/

class HouseClass;
class TeamTypeClass;

bool AutoTest_Active(void);

// An unattended run shows no message box; its script's boxanswer yes|no line answers them, no without one.
bool AutoTest_Box_Answer(void);

// A path a step reads from disk: a relative one lies below the script's folder.
std::string AutoTest_Input_Path(std::string const & path);

// -AUTOTEST-UNCAPPED lets an unattended run play without the frame limit. Each tick does the same work.
void AutoTest_Set_Uncapped(void);
bool AutoTest_Uncapped(void);

// -AUTOTEST-STOP-AFTER-STEPS ends the run on the first game frame after the script's last step, so a script that
// only stops by its time limit does not play on. The log ends with "AUTOTEST steps done".
void AutoTest_Set_Stop_After_Steps(void);

// Writes an "AUTOTEST " debug line only in an unattended run. The format and its arguments are not evaluated
// otherwise, so they may follow pointers that only exist during a test.
// They stop after a line budget, and the detaillog step turns them off or on, so a long run stays under the log size limit.
#define AUTOTEST_LOG(...) do { if (AutoTest_Active() && AutoTest_Detail_Logging()) AutoTest_Write_Line(__VA_ARGS__); } while (0)
// Writes the line after "AUTOTEST ", and tells a waitlog step that waits for its text.
void AutoTest_Write_Line(char const * format, ...);
bool AutoTest_Detail_Logging(void);

// True after a firelog 1 step: each projectile a weapon fires writes an "AUTOTEST fire" line with its frame and origin.
bool AutoTest_Fire_Logging(void);

// True after a logicailog 1 step: LogicClass::AI writes an "AUTOTEST logicai" line for each object whose AI it runs.
bool AutoTest_Logic_AI_Logging(void);

// True after a losslog 1 step: each object that is destroyed writes an "AUTOTEST loss" line.
bool AutoTest_Loss_Logging(void);

// Count for the aiorder step what a house's soldiers dig in and pack up, and the damage it takes from its own side or from radiation.
void AutoTest_Note_Stance_Change(HouseClass const * house);
void AutoTest_Note_Own_Damage(HouseClass const * house, int damage);

// True for a team an airteams or groundteams step keeps its house from picking: any with a member that does not fly, or that does.
bool AutoTest_Refuses_Team(HouseClass const * house, TeamTypeClass const * team);

bool AutoTest_Key_Held(int virtualkey);

// True after a desynccontinue step: the out-of-sync window continues by itself on the machine that decides.
bool AutoTest_Desync_Continue(void);

// Where an unattended run's pointer rests, in window pixels. A script moves it with the windowmove
// and windowclick steps; it starts away from the screen's edges.
void AutoTest_Cursor_Position(int & x, int & y);
bool AutoTest_Load(char const * filename);
// Carries out one script line without a frame number at once, for the agent bridge. False for a line that names no step or
// a wait, which only a script can hold.
bool AutoTest_Run_Line(std::string const & line);
// True while a windowshot or windowdark step waits for its capture; the main loop then runs no game frame and
// calls this again next time round.
bool AutoTest_Capture_Hold(void);
// True while a laserpin step fixes the wall-clock tick and brightness that airstrike laser lines are drawn with.
bool AutoTest_Airstrike_Line_Pin(unsigned & tick, int & brightness);
void AutoTest_Frame(void);

// Ends an unattended run when the game is won or lost, instead of waiting at the score screen.
void AutoTest_Game_Over(bool won);

// Ends a run whose script has requirera2 when the mission was read without Red Alert 2 house numbering.
void AutoTest_Require_RA2_Numbering(bool numbered);

// Ends a run as skipped, with exit code 0, when a file its script names with requirefile is not installed.
void AutoTest_Require_Files(void);

// True once a won mission carried on under continuewin, or a lost one under continuelose, and for the
// rest of the run. The score screen then takes its default instead of waiting for a click, because
// no script step runs while it shows.
bool AutoTest_Post_Win(void);

// True when a score window closes by itself in such a run. A keepscore line leaves it open for the script's menu steps.
bool AutoTest_Closes_Score(void);

class UIWaitBoxClass;

void AutoTest_Loading_Screen_Shown(void);

// While one exists, the converted high-resolution loading pictures a script's hirestage lines name are on disk where the loading
// screen looks for them (the first folder of LoadScreenClass::Hires_Folders), and they are removed again when it ends. A loading
// screen holds one while it looks, since the user directory is not known when the script is read.
class AutoTestHiresStage
{
	public:
		AutoTestHiresStage(void);
		~AutoTestHiresStage(void);
		AutoTestHiresStage(AutoTestHiresStage const &) = delete;
		AutoTestHiresStage & operator=(AutoTestHiresStage const &) = delete;

	private:
		std::vector<std::string> Files;
};
void AutoTest_Load_Progress_Shown(char const * text, double fraction);

// The frame dump saves presented frames with their times, and the load pace holds each loading step, for filming a run (docs/AUTOTEST.md).
// AutoTest_Frame_Dump takes "<fps|all|0> [name]"; the present calls AutoTest_Frame_Dump_Present as it hands a frame over.
void AutoTest_Frame_Dump(char const * argument);
void AutoTest_Frame_Dump_Present(void);
// Draws the pictures the film step wants of this game frame. True when it did, and the frame then needs no wait and no other redraw.
bool AutoTest_Film_Frame(void);
// Whether the script asks for game frames without drawing (the skiprender step).
bool AutoTest_Skip_Render(void);
// Every map draw calls this before it draws, for the drawnpath step.
void AutoTest_Note_Map_Draw(void);
void AutoTest_Load_Pace(void);
void AutoTest_Load_Notice_Shown(UIWaitBoxClass const & notice);
void AutoTest_Rules_Read(void);

// Logs what of the last game could still be there: objects no list of their kind holds, debris, blasts and a held button.
void AutoTest_Log_Leftovers(void);
// Closes the game's window, as its close button and Alt+F4 do.
void AutoTest_Close_Window(void);

// Saves the window once the multiplayer score screen is drawn in full, when a script is running.
void AutoTest_Score_Shown(void);

class HouseClass;
class TriggerTypeClass;

// Counts a spring of a trigger type for the triggerlog and triggercoverage steps and the waittrigger
// wait. TriggerClass::Spring calls it only while a run is active.
void AutoTest_Trigger_Sprung(TriggerTypeClass const * type);

// Counts a unit, infantry, aircraft or structure that a house has just finished producing, so the
// census can report production per house. The RTTI is the object's RTTIType.
void AutoTest_Note_Built(HouseClass const * house, int rtti);

// Forgets the trigger springs, production counts and tagged objects of the scenario that is being cleared, because
// their keys are pointers that a later scenario may reuse.
void AutoTest_Scenario_Cleared(void);
void AutoTest_Game_Loaded(void);

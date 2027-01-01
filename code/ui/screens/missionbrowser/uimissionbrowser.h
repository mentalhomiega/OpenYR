/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "missionlist.h"
#include "ui/uipreview.h"
#include "ui/uiscreen.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

class UIViewClass;


/// <summary>
// The groups the list shows, in the order it shows them.
/// </summary>
enum UIBrowserGroupType
{
	UI_BROWSER_YR_ALLIED,
	UI_BROWSER_YR_SOVIET,
	UI_BROWSER_RA2_BOOT_CAMP,
	UI_BROWSER_RA2_ALLIED,
	UI_BROWSER_RA2_SOVIET,
	UI_BROWSER_OTHER,
	UI_BROWSER_EPILOGUES,
	UI_BROWSER_TESTING,
	UI_BROWSER_GROUP_COUNT
};


/// <summary>
// One mission the browser lists. A mission is a campaign, which starts at the campaign's first map.
/// </summary>
struct UIBrowserMission
{
	// The campaign's section name in its battle file, which the remembered choice keeps.
	std::string Key;

	// The folder of the mission pack the mission belongs to, or empty for a mission of the main game.
	std::string Pack;

	// The campaign's title, shown in the list and above the briefing.
	std::string Title;

	// The map file the campaign starts with, such as ALL01UMD.MAP.
	std::string Map;

	UIBrowserGroupType Group = UI_BROWSER_OTHER;

	// The mod's mission list heading the mission sits under, as an index into UIMissionBrowserState::ListHeadings, or -1
	// for a mission the list does not name, which stays in its Group.
	int ListGroup = -1;

	// The long description the mod's mission list gives, shown as the briefing; empty when the list gives none.
	std::string Description;

	// Whether the map ends the game (its EndOfGame=yes), as a mod's epilogue map does. A mod's grouping file declares which
	// maps are epilogues, which the browser does not list.
	bool Ending = false;

	// The campaign's index in the game's campaign list, which starting the mission selects.
	int Campaign = -1;

	// Whether the player has won the mission before.
	bool Completed = false;

	// The hardest difficulty the mission was won on, as a value of UIMissionBrowserState::Difficulties, or -1 when the win has
	// none on record.
	int WonLevel = -1;

	// Whether Play can start the mission. A mission that cannot start stays listed, greyed out, with Reason.
	bool Playable = true;
	std::string Reason;
};


/// <summary>
// A group of missions. A group is listed under its header, which opens and closes its missions.
/// </summary>
struct UIBrowserGroup
{
	UIBrowserGroupType Type = UI_BROWSER_OTHER;

	// The mod's mission list heading this group shows, or -1 for a group of the Type.
	int ListGroup = -1;
	bool Expanded = true;

	// Indexes into UIMissionBrowserState::Missions, in list order.
	std::vector<int> Missions;
};


/// <summary>
// One line of the list: a group header or a mission. Each line is one element of the list.
/// </summary>
// The star a won mission carries: bronze, silver and gold for the first, second and third difficulty, and an outline for a win
// with no difficulty on record.
enum UIMedalType
{
	UI_MEDAL_NONE,
	UI_MEDAL_OUTLINE,
	UI_MEDAL_BRONZE,
	UI_MEDAL_SILVER,
	UI_MEDAL_GOLD
};


struct UIBrowserRow
{
	bool Header = false;

	// True for the header of a closed group, which the arrow keys open instead of passing over.
	bool Collapsed = false;
	bool Selected = false;
	bool Disabled = false;

	// The group a header opens, or the mission a line shows.
	int Index = -1;

	// The text, which carries the open or closed state of a header and the reason a mission is greyed out.
	std::string Text;

	// The star of a won mission; UI_MEDAL_NONE for any other line.
	int Medal = UI_MEDAL_NONE;

	// For a won mission, the name of the difficulty it was won on, or "Won" with none on record; empty for any other line.
	std::string Status;
};


// A mission pack the Custom side's selector offers.
struct UIBrowserPack
{
	// The pack's folder, which its missions carry as UIBrowserMission::Pack.
	std::string Folder;
	std::string Name;

	// The mission last selected in the pack, by its key, which choosing the pack selects again.
	std::string LastMission;
};


// What one side of the list holds: the main game's missions (Campaign) or those of the active mission packs (Custom). The
// state keeps the side on show in its own members and the other side in Other, and the toggle swaps them.
struct UIBrowserSideType
{
	std::vector<UIBrowserMission> Missions;
	std::vector<UIBrowserGroup> Groups;

	// The headings of the mod's mission list, in order. They make the first groups when the list is in use.
	std::vector<std::string> ListHeadings;

	// The same headings without the name of their mission pack, for a list that shows one pack alone. An empty one, or a
	// heading past the end, shows as it is in ListHeadings.
	std::vector<std::string> PackHeadings;

	// The mission the briefing shows, as an index into Missions, or -1 for none.
	int Selected = -1;

	// What the side says while it lists no mission: a title and the line under it.
	std::string Empty;
	std::string EmptyNote;
};


struct UIMissionBrowserState
{
	std::vector<UIBrowserMission> Missions;
	std::vector<UIBrowserGroup> Groups;
	std::vector<UIBrowserRow> Rows;
	std::vector<UIChoice> Difficulties;

	// The headings of the mod's mission list, in order. They make the first groups when the list is in use.
	std::vector<std::string> ListHeadings;
	std::vector<std::string> PackHeadings;

	// The mission packs of the Custom side by name, and the folder of the one it shows alone; empty shows them all.
	std::vector<UIBrowserPack> Packs;
	std::string PackShown;

	// The selector: "All packs" and each pack, or the one pack there is, with the place of the one chosen.
	std::vector<UIChoice> PackChoices;
	int PackChoice = 0;

	// How many missions the chosen pack or all of them have and how many are won, in words.
	std::string PackCount;

	// What came of the pack added, renamed or removed last; empty when there is nothing to tell.
	std::string PackNote;

	// Whether one pack is chosen, which Rename and Remove act on, and whether its name is being typed.
	bool OnePack = false;
	bool Renaming = false;
	std::string PackName;

	// The mission the briefing shows, as an index into Missions, or -1 for none.
	int Selected = -1;
	int Difficulty = 0;

	// Whether the list on show is the custom missions of the mission packs; the other side is kept in Other.
	bool Custom = false;
	UIBrowserSideType Other;
	std::string Empty;
	std::string EmptyNote;

	// Whether a mission is selected, so the page has a briefing to show.
	bool HasMission = false;

	// The selected mission's group title, title, map file, briefing and picture.
	std::string Subtitle;
	std::string Title;
	std::string MapName;
	std::string Briefing;

	// The briefing's paragraphs, which the page shows one block each, with space between them.
	std::vector<std::string> Paragraphs;
	UIMapPreviewImage Preview;

	// The line under the list: why Play is off, empty when it is on.
	std::string Notice;

	// The selected mission's win in words ("Won on Hard"); empty for a mission not won or while progress is not shown.
	std::string Won;

	// The selected mission's star, a UIMedalType.
	int WonMedal = UI_MEDAL_NONE;

	// Whether a group's header counts the missions won (the Mission progress setting).
	bool ShowProgress = false;

	// Whether the raw identifiers of the mission, its map file name, show. They do only in debug mode.
	bool ShowIds = false;

	// Whether Play starts the selected mission.
	bool Playable = false;

	// Whether the selected mission has a picture; a map file without a preview section has none.
	bool HasPreview = false;
};


// What came of a change to the packs.
struct UIPackChange
{
	// Whether the packs are to be read again.
	bool Changed = false;

	// The pack to show, by folder; empty keeps the choice.
	std::string Folder;

	// What to tell. With Count set, the number of the pack's missions stands after it.
	std::string Note;
	bool Count = false;
	std::string More;
};


/// <summary>
// The engine side of the browser, which reads what a selected mission shows.
/// </summary>
class UIMissionBrowserServiceClass
{
	public:
		virtual ~UIMissionBrowserServiceClass(void) = default;

		/// <summary>
		// Fills the briefing, the map picture and the map name for the mission at index.
		/// </summary>
		virtual void Show_Mission(UIMissionBrowserState & state, int index) = 0;

		// The file dropped on the window since the last call, and the one the player picks; empty for none.
		virtual std::string Dropped_File(void) { return(std::string()); }
		virtual std::string Pick_Pack(void) { return(std::string()); }

		// Installs the pack in a file, asking what the file does not say.
		virtual UIPackChange Add_Pack(std::string const &) { return(UIPackChange()); }

		// Removes a pack once the player has agreed, and writes its name.
		virtual UIPackChange Remove_Pack(UIBrowserPack const &) { return(UIPackChange()); }
		virtual UIPackChange Rename_Pack(UIBrowserPack const &, std::string const &) { return(UIPackChange()); }

		// Reads the missions and packs again after such a change, with what the player had chosen.
		virtual void Read_Again(UIMissionBrowserState &) {}
};


class UIMissionBrowserPresenterClass : public UIPresenterClass
{
	public:
		UIMissionBrowserPresenterClass(UIMissionBrowserServiceClass & service, UIMissionBrowserState state);
		virtual void Execute(UIIntent const & intent) override;
		virtual void Refresh(void) override;

		UIMissionBrowserState State;

		// The campaign that Play accepted, or nothing when the screen was left another way.
		std::optional<int> Picked;

	private:
		void Select(int index);
		void Toggle(int group);
		void Switch_Side(void);
		void Show_Pack(int choice);
		void Apply_Change(UIPackChange const & change);
		UIBrowserPack const * Chosen_Pack(void) const;
		void Add_Pack(std::string const & path);
		void Clear_Mission(void);
		UIMissionBrowserServiceClass & Service;

		// Set while a window of the service is open over the list.
		bool Busy = false;
};


/// <summary>
// Returns the first mission that Play can start, in the order the list shows the groups, or -1 when none can start.
/// </summary>
int UI_Mission_Browser_First_Playable(UIMissionBrowserState const & state);

/// <summary>
// Makes the other side the one on show, and the side on show the other, each with its own selection.
/// </summary>
void UI_Mission_Browser_Switch_Side(UIMissionBrowserState & state);

/// <summary>
// Makes one browser of the two sides, showing the Custom side or the Campaign side. The difficulty and what else both sides
// share is taken from the Campaign side.
/// </summary>
UIMissionBrowserState UI_Mission_Browser_Join_Sides(UIMissionBrowserState campaign, UIMissionBrowserState custom, bool show_custom);

/// <summary>
// Shows one pack of the Custom side alone, by its folder, or every pack for an empty or unknown one: builds the groups and the
// selector's entries and count. The side on show must be the Custom side, or a state that is still to be joined as one.
/// </summary>
void UI_Mission_Browser_Show_Pack(UIMissionBrowserState & state, std::string const & folder);

/// <summary>
// Whether the list shows the mission: every one of the Campaign side, and on the Custom side those of the pack shown.
/// </summary>
bool UI_Mission_Browser_In_Pack_Shown(UIMissionBrowserState const & state, UIBrowserMission const & mission);

/// <summary>
// Names a mission pack's list for the browser: the headings take the pack's name ("Pack: Heading"), or the name alone when the
// list has one heading or none.
/// </summary>
MissionListType UI_Mission_Browser_Name_Pack_List(MissionListType list, std::string const & pack_name);

/// <summary>
// Puts the missions of the pack that no heading holds under a heading of the pack's name.
/// </summary>
void UI_Mission_Browser_Place_Rest(UIMissionBrowserState & state, std::string const & pack, std::string const & pack_name);

/// <summary>
// Fills the groups of the state from its missions, in the order of UIBrowserGroupType. A group with no missions is left out.
/// </summary>
void UI_Mission_Browser_Build_Groups(UIMissionBrowserState & state);

/// <summary>
// Rebuilds the rows of the list from the groups, which header a group shows open or closed, and the selection.
/// </summary>
void UI_Mission_Browser_Layout(UIMissionBrowserState & state);

/// <summary>
// Says how a mission was won, in words: "Won on Hard" with the name the difficulty list gives the level (a mod's own names
// included), or "Won" when no level is on record. Empty for a mission not won, or when the state does not show progress.
/// </summary>
std::string UI_Mission_Browser_Won_Text(UIMissionBrowserState const & state, UIBrowserMission const & mission);

// The star of a win on a difficulty, by its place in the difficulty list (Easy first).
UIMedalType UI_Mission_Level_Medal(int level);

// The star a mission carries, under the same conditions as its win in words.
UIMedalType UI_Mission_Browser_Medal(UIMissionBrowserState const & state, UIBrowserMission const & mission);

/// <summary>
// Returns the title a group header shows.
/// </summary>
char const * UI_Mission_Browser_Group_Title(UIBrowserGroupType type);

/// <summary>
// Returns the title of a group: the mod's mission list heading for a list group, otherwise the title of its type.
/// </summary>
std::string UI_Mission_Browser_Group_Name(UIMissionBrowserState const & state, UIBrowserGroup const & group);

/// <summary>
// Puts the mod's mission list over the missions. A mission whose map the list names as Scenario takes the list's name
// and long description, joins the list's group for it, and sorts into the list's order ahead of the missions the list
// does not name, which keep their order and their own groups. A mission the list turns off cannot start. A list entry
// that names no mission is passed over. Returns how many missions the list placed.
/// </summary>
// For a pack's list named by UI_Mission_Browser_Name_Pack_List, pack_name is the name it put before the headings.
int UI_Mission_Browser_Apply_List(UIMissionBrowserState & state, MissionListType const & list, std::string const & pack = std::string(), std::string const & pack_name = std::string());

/// <summary>
// Puts the mod's own grouping over the missions. The epilogues it declares are taken out of the list, since they are movies
// and not missions. Each mission it names, that the mission list did not already place, joins its heading, after the
// mission list's headings and in the grouping's order. Returns how many missions it placed.
/// </summary>
int UI_Mission_Browser_Apply_Groups(UIMissionBrowserState & state, MissionGroupsType const & groups, std::string const & pack = std::string(), std::string const & pack_name = std::string());

/// <summary>
// Splits a briefing into paragraphs at its blank lines, each one trimmed and with its single line breaks kept. An empty
// briefing gives no paragraph.
/// </summary>
std::vector<std::string> UI_Mission_Browser_Paragraphs(std::string const & briefing);

std::unique_ptr<UIViewClass> UI_Mission_Browser_View(UIMissionBrowserPresenterClass & presenter);

/// <summary>
// Lists the missions of the battle files and runs the browser. Returns the campaign that Play started, and sets the
// difficulty and the remembered mission, or nothing when the player backs out.
/// </summary>
std::optional<int> UI_Mission_Browser_Dialog(void);

// Opens the list on that pack the next time, by the pack's own folder name.
void UI_Mission_Browser_Open_Pack(std::string const & folder);

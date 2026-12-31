/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/screens/room/uiroom.h"

#include "playerlimits.h"
#include "strutil.h"
#include "ui/rml/rmlsettingrows.h"
#include "ui/screens/colorpick/uicolorpick.h"
#include "ui/screens/colorpick/uicolorpickview.h"
#include "ui/uiclamp.h"

#include <RmlUi/Core/Context.h>
#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>
#include <algorithm>
#include <string_view>


namespace
{

enum class RoomGroup { MATCH, SPECTATORS, RULES, WORLD, COUNT };

char const * const GroupNames[static_cast<int>(RoomGroup::COUNT)] = {"Match", "Spectators", "Rules", "World"};

// The groups of the left column; the others stand in the right one.
bool In_Left_Column(RoomGroup group)
{
	return(group == RoomGroup::MATCH || group == RoomGroup::SPECTATORS);
}


// One option every room has: a switch or a number.
struct RoomOptionType
{
	char const * Key;
	char const * Label;
	char const * Tip;
	RoomGroup Group;
	bool UIRoomOptions::* Switch;
	int UIRoomOptions::* Number;
};

RoomOptionType const RoomOptions[] = {
	{"Speed", "Game Speed", "How fast the game runs, from the slowest to the fastest.", RoomGroup::MATCH, nullptr, &UIRoomOptions::GameSpeed},
	{"Credits", "Credits", "The money each player starts with.", RoomGroup::MATCH, nullptr, &UIRoomOptions::Credits},
	{"Units", "Unit Count", "How many units each player starts with.", RoomGroup::MATCH, nullptr, &UIRoomOptions::UnitCount},
	{"Tech", "Tech Level", "The highest tech level that players can build.", RoomGroup::MATCH, nullptr, &UIRoomOptions::TechLevel},
	{"ExtraSeats", "Extra Seats", "Seats for more players than the map has numbered starts. The extra players start on open ground.", RoomGroup::MATCH, nullptr, &UIRoomOptions::ExtraSeats},
	{"LateSpectators", "Late Spectators", "", RoomGroup::SPECTATORS, &UIRoomOptions::LateSpectators, nullptr},
	{"UnlimitedSpectators", "Unlimited", "", RoomGroup::SPECTATORS, &UIRoomOptions::UnlimitedSpectators, nullptr},
	{"Short", "Short Game", "A player is out once they have no buildings and no MCV left.", RoomGroup::RULES, &UIRoomOptions::ShortGame, nullptr},
	{"Bases", "Bases", "Players begin with an MCV. Off, they begin with units only.", RoomGroup::RULES, &UIRoomOptions::Bases, nullptr},
	{"Allies", "Allies Allowed", "Players may form alliances during the game.", RoomGroup::RULES, &UIRoomOptions::Allies, nullptr},
	{"Buildoffally", "Build Off Ally", "Players can build next to the structures of their allies.", RoomGroup::RULES, &UIRoomOptions::BuildOffAlly, nullptr},
	{"Redeploy", "Re-Deployable MCV", "A Construction Yard can be packed back into an MCV and moved.", RoomGroup::RULES, &UIRoomOptions::Redeploy, nullptr},
	{"Engineer", "Multi Engineer", "Capturing a building takes several Engineers, not just one.", RoomGroup::RULES, &UIRoomOptions::MultiEngineer, nullptr},
	{"Truce", "Harvester Truce", "Harvesters are left alone by enemy units.", RoomGroup::RULES, &UIRoomOptions::HarvesterTruce, nullptr},
	{"Fog", "Fog Of War", "Ground you are not looking at is hidden, so you cannot see enemy moves.", RoomGroup::RULES, &UIRoomOptions::FogOfWar, nullptr},
	{"Superweapons", "Superweapons", "Superweapon buildings can be built.", RoomGroup::WORLD, &UIRoomOptions::SuperWeapons, nullptr},
	{"Crates", "Crates", "Bonus crates appear on the map for anyone to collect.", RoomGroup::WORLD, &UIRoomOptions::Crates, nullptr},
	{"Bridges", "Bridges Destroyable", "Bridges can be destroyed, which cuts the way across.", RoomGroup::WORLD, &UIRoomOptions::Bridges, nullptr},
};


bool Room_Has(UIRoomSetup const & setup, RoomOptionType const & option)
{
	if (option.Switch == &UIRoomOptions::Allies) {
		return(setup.AlliesRow);
	}
	if (option.Number == &UIRoomOptions::ExtraSeats) {
		return(setup.SeatsRow);
	}
	if (option.Switch == &UIRoomOptions::UnlimitedSpectators && !setup.UnlimitedRow) {
		return(false);
	}
	return(option.Group != RoomGroup::SPECTATORS || setup.LateRow);
}


// Whether a mod's declared options take the option's place.
bool Is_Replaced(RoomOptionType const & option)
{
	return(option.Group != RoomGroup::SPECTATORS && option.Number != &UIRoomOptions::ExtraSeats);
}


bool Is_Locked(UIRoomSetup const & setup, RoomOptionType const & option)
{
	return((option.Switch == &UIRoomOptions::Bases && setup.BasesLocked) || (option.Switch == &UIRoomOptions::Allies && setup.AlliesLocked));
}


// What a switch shows: the mode's setting where the mode has one, and the room's choice otherwise.
bool Shown_Switch(UIRoomSetup const & setup, RoomOptionType const & option)
{
	if (Is_Locked(setup, option)) {
		return(option.Switch != &UIRoomOptions::Allies || setup.ModeAllies);
	}
	return(setup.*option.Switch);
}


void Set_Range(UIRoomSetup const & setup, RoomOptionType const & option, UISettingRow & row)
{
	if (option.Number == &UIRoomOptions::GameSpeed) {
		row.Max = 6;
	} else if (option.Number == &UIRoomOptions::Credits) {
		row.Min = setup.CreditsMin;
		row.Max = setup.CreditsMax;
		row.Step = setup.CreditsStep;
	} else if (option.Number == &UIRoomOptions::UnitCount) {
		row.Min = setup.UnitCountMin;
		row.Max = setup.UnitCountMax;
	} else if (option.Number == &UIRoomOptions::TechLevel) {
		row.Min = 1;
		row.Max = setup.TechLevelMax;
	} else {
		row.Max = setup.ExtraSeatsMax;
	}
}


UISettingRow Row_Of(UIRoomSetup const & setup, RoomOptionType const & option)
{
	UISettingRow row;
	row.Key = option.Key;
	row.Label = option.Label;
	row.Tip = option.Tip;
	if (option.Switch != nullptr) {
		row.Kind = UISettingRowKind::SWITCH;
		row.Value = Shown_Switch(setup, option) ? 1 : 0;
		row.Default = setup.Defaults.*option.Switch ? 1 : 0;
	} else {
		row.Kind = UISettingRowKind::SLIDER;
		row.Value = setup.*option.Number;
		row.Default = setup.Defaults.*option.Number;
		Set_Range(setup, option, row);
	}
	if (option.Switch == &UIRoomOptions::LateSpectators) {
		row.Tip = setup.LateTip;
	} else if (option.Switch == &UIRoomOptions::UnlimitedSpectators) {
		row.Tip = setup.UnlimitedTip;
		row.Needs = "LateSpectators";
	}
	if (Is_Locked(setup, option)) {
		row.Locked = true;
		row.Note = "Set by the mode";
		row.Tip = "Set by the game mode. " + row.Tip;
	}
	return(row);
}


UISettingRow Heading_Row(RoomGroup group)
{
	UISettingRow row;
	row.Kind = UISettingRowKind::HEADING;
	row.Label = GroupNames[static_cast<int>(group)];
	return(row);
}

}


std::vector<std::vector<UISettingRow>> UI_Room_Option_Columns(UIRoomSetup const & setup, bool has_declared, std::vector<UISettingRow> const & declared, bool read_only)
{
	std::vector<std::vector<UISettingRow>> columns(2);
	for (int index = 0; index < static_cast<int>(RoomGroup::COUNT); index++) {
		RoomGroup const group = static_cast<RoomGroup>(index);
		std::vector<UISettingRow> rows;
		for (RoomOptionType const & option : RoomOptions) {
			if (option.Group == group && Room_Has(setup, option) && !(has_declared && Is_Replaced(option))) {
				rows.push_back(Row_Of(setup, option));
			}
		}
		// A mod's drop-downs stand under Match and its switches under Rules.
		for (UISettingRow const & row : declared) {
			if (has_declared && group == (row.Kind == UISettingRowKind::SWITCH ? RoomGroup::RULES : RoomGroup::MATCH)) {
				rows.push_back(row);
			}
		}
		if (rows.empty()) {
			continue;
		}
		std::vector<UISettingRow> & column = columns[In_Left_Column(group) ? 0 : 1];
		column.push_back(Heading_Row(group));
		column.insert(column.end(), rows.begin(), rows.end());
	}
	for (std::vector<UISettingRow> & column : columns) {
		for (UISettingRow & row : column) {
			if (read_only && row.Kind != UISettingRowKind::HEADING && !row.Locked) {
				row.Locked = true;
				row.Tip = "Set by the host. " + row.Tip;
			}
		}
		UI_Setting_Rows_Refresh(column, [](SettingCondition) { return(true); });
	}
	return(columns);
}


bool UI_Room_Option_Execute(UIRoomSetup & setup, std::string const & intent, int value)
{
	for (RoomOptionType const & option : RoomOptions) {
		if (!Equals_No_Case(option.Key, intent)) {
			continue;
		}
		if (!Room_Has(setup, option) || Is_Locked(setup, option)) {
			return(true);
		}
		if (option.Number != nullptr) {
			UISettingRow const row = Row_Of(setup, option);
			setup.*option.Number = Clamp_Low_Wins(value, row.Min, row.Max);
			return(true);
		}

		bool const on = value != 0;
		if (option.Switch == &UIRoomOptions::UnlimitedSpectators && !setup.LateSpectators) {
			return(true);
		}
		setup.*option.Switch = on;
		// A game without bases cannot be a short one, and only late spectators can be unlimited.
		if (option.Switch == &UIRoomOptions::Bases && !on) {
			setup.ShortGame = false;
		} else if (option.Switch == &UIRoomOptions::ShortGame && on) {
			setup.Bases = true;
		} else if (option.Switch == &UIRoomOptions::LateSpectators && !on) {
			setup.UnlimitedSpectators = false;
		}
		return(true);
	}
	return(false);
}


void UI_Room_Options_Reset(UIRoomSetup & setup)
{
	UIRoomOptions const before = setup;
	static_cast<UIRoomOptions &>(setup) = setup.Defaults;
	setup.ExtraSeats = before.ExtraSeats;
	for (RoomOptionType const & option : RoomOptions) {
		if (option.Switch != nullptr && (Is_Locked(setup, option) || !Room_Has(setup, option))) {
			setup.*option.Switch = before.*option.Switch;
		}
	}
}


std::vector<UIRoomChange> UI_Room_Changes(std::vector<std::vector<UISettingRow>> const & columns)
{
	std::vector<UIRoomChange> changes;
	for (std::vector<UISettingRow> const & column : columns) {
		for (UISettingRow const & row : column) {
			if (row.Kind == UISettingRowKind::HEADING || row.Value == row.Default) {
				continue;
			}
			changes.push_back({row.Label, row.Kind == UISettingRowKind::SWITCH ? (row.On ? "On" : "Off") : row.ValueText, row.Tip});
		}
	}
	return(changes);
}


UIRoomRow const * UIRoomState::Row_At(int place) const
{
	return(Index_In_Range(place, Rows.size()) ? &Rows[place] : nullptr);
}


UIRoomRow const * UIRoomState::Row_Keyed(std::string const & key) const
{
	for (UIRoomRow const & row : Rows) {
		if (!key.empty() && row.Key == key) {
			return(&row);
		}
	}
	return(nullptr);
}


std::string UI_Room_Level_Name(int level)
{
	static char const * const names[] = {"Easy", "Medium", "Hard"};
	return(names[std::clamp(level, 0, 2)]);
}


std::string UI_Room_Team_Name(int team)
{
	return(team >= 0 && team < MAX_ROOM_TEAMS ? std::string(1, static_cast<char>('A' + team)) : std::string("None"));
}


void UI_Room_Show_Style(UIRoomRow & row, ComputerAIType ai, int style)
{
	if (ai == ComputerAIType::ADVANCED) {
		std::string const name = Play_Style_Choice_Key(style);
		// Beside the difficulty the word alone would read as a random difficulty.
		row.Style = style == PLAY_STYLE_RANDOM ? name + " style" : name;
		row.StatusTip = "Style: " + name;
	}
}


std::vector<UIRoomOption> UI_Room_Teams(void)
{
	std::vector<UIRoomOption> teams;
	for (int team = -1; team < MAX_ROOM_TEAMS; team++) {
		UIRoomOption option;
		option.Label = UI_Room_Team_Name(team);
		option.Value = team;
		teams.push_back(option);
	}
	return(teams);
}


void UI_Room_Name_Choices(UIRoomState const & room, UIRoomRow & row)
{
	if (Index_In_Range(row.Side, room.Sides.size())) {
		row.SideName = room.Sides[row.Side].Label;
		row.SideTip = room.Sides[row.Side].Tip;
	}
	row.TeamName = Index_In_Range(row.Team, room.Teams.size()) ? room.Teams[row.Team].Label : std::string();
	row.StartName = Index_In_Range(row.Start, room.Starts.size()) ? room.Starts[row.Start].Label : std::string();
}


bool UI_Room_Window_Execute(UIRoomState & room, UIIntent const & intent)
{
	bool const closes = intent.Name == "cancel" || intent.Name == "ok";
	if (room.OptionsOpen && (closes || intent.Name == "optionsdone")) {
		room.OptionsOpen = false;
		return(true);
	}
	if (room.Computer.Open && (closes || intent.Name == "computerdone")) {
		room.Computer.Open = false;
		return(true);
	}
	if (intent.Name == "optionsopen") {
		room.Computer.Open = false;
		room.OptionsOpen = true;
		return(true);
	}
	if (intent.Name == "computeropen") {
		UIRoomRow const * const row = room.Row_At(intent.Value);
		if (row != nullptr && row->CanOpen) {
			room.Picked = intent.Value;
			room.Computer.Open = true;
			room.Computer.Row = intent.Value;
			room.Computer.Key = row->Key;
		}
		return(true);
	}
	return(intent.Name == "optionsdone" || intent.Name == "computerdone");
}


void UI_Room_Settle_Window(UIRoomState & room, ComputerAIType ai, int level, int style)
{
	UIRoomRow const * const row = room.Row_At(room.Computer.Row);
	if (row == nullptr || !row->CanOpen) {
		room.Computer.Open = false;
		return;
	}
	room.Computer.Title = row->Name;
	room.Computer.Color = row->Color;
	room.Computer.AI = static_cast<int>(ai);
	room.Computer.Level = level;
	room.Computer.HasStyles = ai == ComputerAIType::ADVANCED;
	room.Computer.Style = room.Computer.HasStyles ? style : UIRoomComputerWindow::NO_STYLE;
	room.Computer.CanCopy = std::count_if(room.Rows.begin(), room.Rows.end(), [](UIRoomRow const & each) { return(each.Computer); }) > 1;
}


std::vector<UIMapPin> UI_Room_Pins(std::vector<UIMapPinSpot> const & spots, UIRoomState const & room)
{
	std::vector<UIMapPin> pins;
	for (UIMapPinSpot const & spot : spots) {
		auto const holder = std::find_if(room.Rows.begin(), room.Rows.end(), [&spot](UIRoomRow const & row) { return(row.StartNumber == spot.Number); });
		bool const held = holder != room.Rows.end();
		UIMapPin pin = UI_Map_Pin_Make(spot, held ? holder->Name : std::string(), held ? holder->Swatch : std::string());
		for (int index = 0; index < static_cast<int>(room.Starts.size()); index++) {
			if (room.Starts[index].Label == std::to_string(spot.Number) && !room.Starts[index].Disabled) {
				pin.Choice = index;
			}
		}
		pins.push_back(pin);
	}
	return(pins);
}


namespace
{

// The gap in dp between a computer player's button and the window it opens.
constexpr float WINDOW_GAP = 6.0f;


class UIRoomViewClass : public UIColorPickViewClass
{
	public:
		UIRoomViewClass(UIPresenterClass & presenter, UIRoomState & room, UIColorPickState & picker, UIMapPreviewImage const & preview) :
			UIColorPickViewClass(presenter, "room.rml", "room"),
			Room(room),
			Picker(picker),
			Preview(preview)
		{
		}

		virtual void Loaded(void) override
		{
			UIColorPickViewClass::Loaded();
			if (Document() != nullptr) {
				Document()->SetClass("host", Room.Host);
				Document()->SetClass("guest", !Room.Host);
				Document()->SetClass("skirmish", Room.Skirmish);
				Document()->SetClass("online", Room.Online);
			}
		}

		virtual void Sync(void) override
		{
			for (char const * name : Live) {
				Model.DirtyVariable(name);
			}
			if (Rml::Element * chat = Element("chat")) {
				chat->SetScrollTop(chat->GetScrollHeight());
			}
			Show_Surface("preview", Shown, Preview);
			Fit_Overlay("preview", "pins", Preview, PinFit);
			Show_Picker(Picker);
		}

		virtual void Placed(void) override
		{
			UIColorPickViewClass::Placed();
			for (UIRoomRow const & row : Room.Rows) {
				for (char const * box : {"side", "team", "start"}) {
					if (!row.Key.empty()) {
						UI_Rml_Show_Selection(Document(), box + row.Key);
					}
				}
			}
			for (char const * box : {"lobby-mode", "presetlist", "computer-ai", "computer-level", "computer-style"}) {
				UI_Rml_Show_Selection(Document(), box);
			}
			for (std::vector<UISettingRow> const & column : Room.Columns) {
				for (UISettingRow const & row : column) {
					if (row.Kind == UISettingRowKind::CHOICE) {
						UI_Rml_Show_Selection(Document(), row.ElementId);
					}
				}
			}
			Place_Computer_Window();
			Move_Focus();
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override;

	private:
		Rml::Element * Element(std::string const & id) const
		{
			return(Document() != nullptr ? Document()->GetElementById(id) : nullptr);
		}

		void Focus(std::string const & id)
		{
			if (Rml::Element * element = Element(id)) {
				element->Focus();
			}
		}

		/// <summary>
		/// Stands the computer window under the button that opened it, or over the button when there is no room below.
		/// </summary>
		void Place_Computer_Window(void)
		{
			Rml::Element * const button = Room.Computer.Open ? Element("kind" + Room.Computer.Key) : nullptr;
			Rml::Element * const window = Element("computer-window");
			Rml::Element * const layer = Element("computer");
			if (button == nullptr || window == nullptr || layer == nullptr) {
				return;
			}
			float const gap = WINDOW_GAP * Document()->GetContext()->GetDensityIndependentPixelRatio();
			Rml::Vector2f const size = window->GetBox().GetSize(Rml::BoxArea::Border);
			Rml::Vector2f const held = button->GetBox().GetSize(Rml::BoxArea::Border);
			Rml::Vector2f const at = button->GetAbsoluteOffset(Rml::BoxArea::Border) - layer->GetAbsoluteOffset(Rml::BoxArea::Border);
			Rml::Vector2f const bounds = layer->GetBox().GetSize(Rml::BoxArea::Border);
			float const below = at.y + held.y + gap;
			float const top = below + size.y <= bounds.y ? below : std::max(0.0f, at.y - gap - size.y);
			float const left = std::clamp(at.x + held.x - size.x, 0.0f, std::max(0.0f, bounds.x - size.x));
			if (top != WindowTop || left != WindowLeft) {
				WindowTop = top;
				WindowLeft = left;
				window->SetProperty(Rml::PropertyId::Left, Rml::Property(left, Rml::Unit::PX));
				window->SetProperty(Rml::PropertyId::Top, Rml::Property(top, Rml::Unit::PX));
			}
		}

		/// <summary>
		/// Gives the focus to a window that opened, and back to the button it was opened from when it closes.
		/// </summary>
		void Move_Focus(void)
		{
			if (Room.OptionsOpen != OptionsShown) {
				OptionsShown = Room.OptionsOpen;
				Focus(OptionsShown ? "options-done" : "options-open");
			}
			if (Room.Computer.Open != ComputerShown) {
				ComputerShown = Room.Computer.Open;
				Focus(ComputerShown ? std::string("computer-ai") : "kind" + Room.Computer.Key);
			}
		}

		UIRoomState & Room;
		UIColorPickState & Picker;
		UIMapPreviewImage const & Preview;
		// The names of the bound values, which Sync marks as changed.
		std::vector<char const *> Live;
		int Shown = -1;
		// Where the pins' layer lies over the preview (see Fit_Overlay).
		int PinFit[4] = {-1, -1, -1, -1};
		float WindowTop = -1.0f;
		float WindowLeft = -1.0f;
		bool OptionsShown = false;
		bool ComputerShown = false;
};


bool Register_Structs(Rml::DataModelConstructor & model)
{
	Rml::StructHandle<UIRoomOption> option = model.RegisterStruct<UIRoomOption>();
	Rml::StructHandle<UIRoomChatLine> line = model.RegisterStruct<UIRoomChatLine>();
	Rml::StructHandle<UIRoomChange> change = model.RegisterStruct<UIRoomChange>();
	Rml::StructHandle<UIRoomRow> row = model.RegisterStruct<UIRoomRow>();
	if (!option || !line || !change || !row) {
		return(false);
	}
	option.RegisterMember("label", &UIRoomOption::Label);
	option.RegisterMember("disabled", &UIRoomOption::Disabled);
	option.RegisterMember("watch", &UIRoomOption::Watch);
	option.RegisterMember("computeronly", &UIRoomOption::ComputerOnly);
	line.RegisterMember("text", &UIRoomChatLine::Text);
	line.RegisterMember("color", &UIRoomChatLine::Color);
	change.RegisterMember("label", &UIRoomChange::Label);
	change.RegisterMember("value", &UIRoomChange::Value);
	change.RegisterMember("tip", &UIRoomChange::Tip);

	row.RegisterMember("key", &UIRoomRow::Key);
	row.RegisterMember("name", &UIRoomRow::Name);
	row.RegisterMember("color", &UIRoomRow::Color);
	row.RegisterMember("own", &UIRoomRow::Own);
	row.RegisterMember("computer", &UIRoomRow::Computer);
	row.RegisterMember("nameedit", &UIRoomRow::NameEdit);
	row.RegisterMember("edit", &UIRoomRow::Edit);
	row.RegisterMember("selected", &UIRoomRow::Selected);
	row.RegisterMember("ignored", &UIRoomRow::Ignored);
	row.RegisterMember("side", &UIRoomRow::Side);
	row.RegisterMember("team", &UIRoomRow::Team);
	row.RegisterMember("start", &UIRoomRow::Start);
	row.RegisterMember("sidelock", &UIRoomRow::SideLock);
	row.RegisterMember("colorlock", &UIRoomRow::ColorLock);
	row.RegisterMember("teamlock", &UIRoomRow::TeamLock);
	row.RegisterMember("startlock", &UIRoomRow::StartLock);
	row.RegisterMember("sidename", &UIRoomRow::SideName);
	row.RegisterMember("sidetip", &UIRoomRow::SideTip);
	row.RegisterMember("colorname", &UIRoomRow::ColorName);
	row.RegisterMember("colortip", &UIRoomRow::ColorTip);
	row.RegisterMember("swatch", &UIRoomRow::Swatch);
	row.RegisterMember("teamname", &UIRoomRow::TeamName);
	row.RegisterMember("startname", &UIRoomRow::StartName);
	row.RegisterMember("level", &UIRoomRow::Level);
	row.RegisterMember("style", &UIRoomRow::Style);
	row.RegisterMember("canopen", &UIRoomRow::CanOpen);
	row.RegisterMember("status", &UIRoomRow::Status);
	row.RegisterMember("statustip", &UIRoomRow::StatusTip);
	row.RegisterMember("note", &UIRoomRow::Note);
	return(model.RegisterArray<std::vector<UIRoomOption>>()
		&& model.RegisterArray<std::vector<UIRoomChatLine>>()
		&& model.RegisterArray<std::vector<UIRoomChange>>()
		&& model.RegisterArray<std::vector<UIRoomRow>>()
		&& UI_Register_Map_Pin(model)
		&& model.RegisterArray<std::vector<UIMapPin>>()
		&& UI_Rml_Setting_Rows_Register(model)
		&& model.RegisterArray<std::vector<std::vector<UISettingRow>>>());
}


bool UIRoomViewClass::Bind(Rml::DataModelConstructor & model)
{
	if (!Register_Structs(model) || !UI_Bind_Color_Picker(model, Picker, Live)) {
		return(false);
	}
	bool good = true;
	auto live = [&](char const * name, auto * value) {
		Live.push_back(name);
		good = good && model.Bind(name, value);
	};
	live("host", &Room.Host);
	live("skirmish", &Room.Skirmish);
	live("online", &Room.Online);
	live("roomtitle", &Room.RoomTitle);
	live("roomtip", &Room.RoomTip);
	live("handle", &Room.Handle);
	live("rows", &Room.Rows);
	live("waiting", &Room.Waiting);
	live("sides", &Room.Sides);
	live("teams", &Room.Teams);
	live("starts", &Room.Starts);
	live("canadd", &Room.CanAdd);
	live("addtip", &Room.AddTip);
	live("canremove", &Room.CanRemove);
	live("removetip", &Room.RemoveTip);
	live("computeropen", &Room.Computer.Open);
	live("computername", &Room.Computer.Title);
	live("computercolor", &Room.Computer.Color);
	live("computerai", &Room.Computer.AI);
	live("computerlevel", &Room.Computer.Level);
	live("advancedname", &Room.Computer.AdvancedName);
	live("computerhelp", &Room.Computer.Help);
	live("computerstyle", &Room.Computer.Style);
	live("hasstyles", &Room.Computer.HasStyles);
	live("stylehelp", &Room.Computer.StyleHelp);
	live("nostylehelp", &Room.Computer.NoStyleHelp);
	live("cancopy", &Room.Computer.CanCopy);
	live("mapname", &Room.MapName);
	live("pins", &Room.Pins);
	live("modeson", &Room.HasModes);
	live("modes", &Room.Modes);
	live("mode", &Room.Mode);
	live("modetip", &Room.ModeTip);
	live("optionsopen", &Room.OptionsOpen);
	live("optioncolumns", &Room.Columns);
	live("changes", &Room.Changes);
	live("chat", &Room.Chat);
	live("say", &Room.Say);
	live("networkline", &Room.NetworkLine);
	live("networktip", &Room.NetworkTip);
	live("notice", &Room.Notice);
	live("startnote", &Room.StartNote);
	live("seatnote", &Room.SeatNote);
	live("leavelabel", &Room.LeaveLabel);
	live("leavetip", &Room.LeaveTip);
	live("cango", &Room.CanGo);
	live("goforces", &Room.GoForces);
	live("canaccept", &Room.CanAccept);
	live("forceopen", &Room.ForceOpen);
	live("forcetext", &Room.ForceText);
	live("hosttools", &Room.HostTools);
	live("locked", &Room.Locked);
	live("autostart", &Room.AutoStart);
	live("canban", &Room.CanBan);
	live("bantip", &Room.BanTip);
	live("canignore", &Room.CanIgnore);
	live("ignorelabel", &Room.IgnoreLabel);
	live("ignoretip", &Room.IgnoreTip);
	live("presetson", &Room.PresetsOn);
	live("presetlist", &Room.PresetList);
	live("presetpick", &Room.PresetPick);
	live("presetname", &Room.PresetName);
	return(good);
}

}


std::unique_ptr<UIViewClass> UI_Room_View(UIPresenterClass & presenter, UIRoomState & room, UIColorPickState & picker, UIMapPreviewImage const & preview)
{
	return(std::make_unique<UIRoomViewClass>(presenter, room, picker, preview));
}

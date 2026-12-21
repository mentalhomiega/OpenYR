// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 OpenTS contributors

// The lobby's cue watcher and the alert decision: which changes of a room raise which alerts, and what each earns.

#include "ui/uilobbysounds.h"

#include <cstdio>

namespace
{

int Failures = 0;

void Expect(bool ok, char const * what)
{
	if (!ok) {
		std::printf("FAIL: %s\n", what);
		Failures++;
	}
}

UILobbyScene Scene(std::vector<std::string> const & names, std::string const & said = "", bool starting = false)
{
	UILobbyScene scene;
	for (std::string const & name : names) {
		scene.Players.push_back(UILobbyPlayer{name, name == "Me", name == "Pest"});
	}
	scene.LastSaid = said;
	scene.Starting = starting;
	scene.Host = true;
	return(scene);
}

std::vector<UILobbyCue> Cues(std::vector<UILobbyEvent> const & events)
{
	std::vector<UILobbyCue> cues;
	for (UILobbyEvent const & event : events) {
		cues.push_back(event.Cue);
	}
	return(cues);
}

using Cue = UILobbyCue;
using List = std::vector<UILobbyCue>;

void Watcher(void)
{
	UILobbyCuesClass room;
	Expect(Cues(room.Changes(Scene({"Host"}))) == List{}, "the first look is silent");
	Expect(Cues(room.Changes(Scene({"Host"}))) == List{}, "no change, no cue");
	Expect(Cues(room.Changes(Scene({"Host", "Anna"}))) == List{Cue::JOIN}, "a player joins");
	Expect(Cues(room.Changes(Scene({"Host", "Anna", "Bo", "Cy"}))) == (List{Cue::JOIN, Cue::JOIN}), "two join, two cues");
	Expect(Cues(room.Changes(Scene({"Host", "Bo", "Cy"}))) == List{Cue::LEAVE}, "a player leaves");
	Expect(Cues(room.Changes(Scene({"Host", "Bo", "Cy"}, "Bo: hi"))) == List{Cue::MESSAGE}, "a message arrives");
	Expect(Cues(room.Changes(Scene({"Host", "Bo", "Cy"}, "Bo: hi"))) == List{}, "the same newest line is not a new message");
	Expect(Cues(room.Changes(Scene({"Host", "Bo", "Cy"}, "Cy: hi"))) == List{Cue::MESSAGE}, "a new line from another player");
	Expect(Cues(room.Changes(Scene({"Host", "Bo", "Cy"}, ""))) == List{}, "an emptied chat is not a message");
	Expect(Cues(room.Changes(Scene({"Host", "Bo", "Cy"}, "", true))) == List{Cue::START}, "the game is about to start");
	Expect(Cues(room.Changes(Scene({"Host", "Bo", "Cy"}, "", true))) == List{}, "the start cue plays once");

	UILobbyCuesClass busy;
	busy.Changes(Scene({"A"}, "x: 1"));
	Expect(Cues(busy.Changes(Scene({"B"}, "x: 2"))) == (List{Cue::JOIN, Cue::LEAVE, Cue::MESSAGE}), "everything at once keeps the order");

	UILobbyCuesClass ready;
	ready.Changes(Scene({"Host", "Anna"}));
	UILobbyScene all = Scene({"Host", "Anna"});
	all.EveryoneReady = true;
	Expect(Cues(ready.Changes(all)) == List{Cue::READY}, "everyone getting ready is one event");
	Expect(Cues(ready.Changes(all)) == List{}, "and only once");

	UILobbyCuesClass flags;
	flags.Changes(Scene({"Host"}));
	std::vector<UILobbyEvent> const joined = flags.Changes(Scene({"Host", "Me", "Pest"}));
	Expect(joined.size() == 2 && joined[0].Own && !joined[0].Ignored && joined[1].Ignored && !joined[1].Own, "own and ignored players are marked");
	UILobbyScene started = Scene({"Host", "Me", "Pest"}, "", true);
	started.StartedByPlayer = true;
	Expect(flags.Changes(started).front().Own, "a start the player made is marked own");
}

LobbyAlertCase Case(LobbyAlert event)
{
	LobbyAlertCase c;
	c.Event = event;
	c.Host = true;
	c.Mentioned = true;
	c.NowMs = 10000;
	return(c);
}

void Decision(void)
{
	using D = LobbyAlertDecision;
	for (LobbyAlert event : {LobbyAlert::JOIN, LobbyAlert::LEAVE, LobbyAlert::MESSAGE, LobbyAlert::START}) {
		Expect(Lobby_Alert_Decide(Case(event)).Sound, "every sounding event sounds");
		LobbyAlertCase own = Case(event);
		own.Own = true;
		Expect(Lobby_Alert_Decide(own) == D{}, "an own action earns nothing");
		LobbyAlertCase ignored = Case(event);
		ignored.Ignored = true;
		Expect(Lobby_Alert_Decide(ignored) == D{}, "an ignored player earns nothing");
		LobbyAlertCase off = Case(event);
		off.Mode = LobbyAlertMode::OFF;
		Expect(Lobby_Alert_Decide(off) == D{}, "Off earns nothing");
	}

	Expect(Lobby_Alert_Decide(Case(LobbyAlert::JOIN)) == D{true, true}, "a join sounds and flashes the host's button");
	LobbyAlertCase guest = Case(LobbyAlert::JOIN);
	guest.Host = false;
	Expect(Lobby_Alert_Decide(guest) == D{true, false}, "a join in another's room only sounds");
	LobbyAlertCase front = Case(LobbyAlert::JOIN);
	front.InFront = true;
	Expect(Lobby_Alert_Decide(front) == D{true, false}, "a window in front is not flashed");
	LobbyAlertCase sound_only = Case(LobbyAlert::START);
	sound_only.Mode = LobbyAlertMode::SOUND_ONLY;
	Expect(Lobby_Alert_Decide(sound_only) == D{true, false}, "Sound Only does not flash");
	Expect(Lobby_Alert_Decide(Case(LobbyAlert::LEAVE)) == D{true, false}, "a leave never flashes");
	Expect(Lobby_Alert_Decide(Case(LobbyAlert::START)) == D{true, true}, "the start flashes");
	LobbyAlertCase plain = Case(LobbyAlert::MESSAGE);
	plain.Mentioned = false;
	Expect(Lobby_Alert_Decide(plain) == D{true, false}, "a message flashes only when it names the player");
	Expect(Lobby_Alert_Decide(Case(LobbyAlert::MESSAGE)) == D{true, true}, "a message that names the player flashes");
	Expect(Lobby_Alert_Decide(Case(LobbyAlert::READY)) == D{false, true}, "everyone ready flashes the host's button, with no sound");
	LobbyAlertCase ready_guest = Case(LobbyAlert::READY);
	ready_guest.Host = false;
	Expect(Lobby_Alert_Decide(ready_guest) == D{}, "ready is for the host");

	LobbyAlertCase forced_off = Case(LobbyAlert::JOIN);
	forced_off.SoundForced = false;
	Expect(Lobby_Alert_Decide(forced_off) == D{false, true}, "a mod can mute the sounds");
	LobbyAlertCase forced_on = Case(LobbyAlert::JOIN);
	forced_on.Mode = LobbyAlertMode::OFF;
	forced_on.SoundForced = true;
	Expect(Lobby_Alert_Decide(forced_on) == D{true, false}, "a mod can force the sounds on");

	LobbyAlertCase soon = Case(LobbyAlert::JOIN);
	soon.LastSoundMs = 9600;
	Expect(!Lobby_Alert_Decide(soon).Sound, "a second sound within 500 ms is dropped");
	soon.LastSoundMs = 9500;
	Expect(Lobby_Alert_Decide(soon).Sound, "500 ms later it sounds");

	LobbyAlertGateClass gate;
	LobbyAlertCase a = Case(LobbyAlert::JOIN);
	Expect(gate.Decide(a).Sound, "the gate lets the first through");
	a.NowMs += 100;
	Expect(!gate.Decide(a).Sound, "and holds a join 100 ms later");
	a.Event = LobbyAlert::LEAVE;
	Expect(gate.Decide(a).Sound, "but another kind has its own gap");
	a.Event = LobbyAlert::JOIN;
	a.NowMs += 450;
	Expect(gate.Decide(a).Sound, "the held join did not move the gap");
}

void Names(void)
{
	Expect(Lobby_Line_Names("Bo: hey Anna, ready?", "Anna"), "a name in the text");
	Expect(Lobby_Line_Names("Bo: hey anna", "Anna"), "any letter case");
	Expect(!Lobby_Line_Names("Anna: hello", "Anna"), "the speaker's own prefix is not a mention");
	Expect(!Lobby_Line_Names("Bo: Annabel is here", "Anna"), "only a whole word");
	Expect(Lobby_Line_Names("* Bo waves at Anna", "Anna"), "an action's text");
	Expect(!Lobby_Line_Names("* Anna waves", "Anna"), "an action's speaker is not a mention");
	Expect(!Lobby_Line_Names("Bo: hi", ""), "an empty name matches nothing");
}

}


int main()
{
	Watcher();
	Decision();
	Names();
	std::printf(Failures == 0 ? "lobbycues: all passed\n" : "lobbycues: %d failed\n", Failures);
	return(Failures == 0 ? 0 : 1);
}

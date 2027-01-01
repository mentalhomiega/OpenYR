/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins when the window that installs a mission pack asks, what it asks, and that it asks nothing when the file says it all.

#include "ui/screens/packinstall/uipackinstall.h"

#include <cstdio>
#include <string>

namespace {

int Failures = 0;
int Checked = 0;


void Check(bool passed, char const * what)
{
	Checked++;
	if (!passed) {
		Failures++;
		std::printf("FAILED: %s\n", what);
	}
}


class FakeServiceClass : public UIPackInstallServiceClass
{
	public:
		virtual bool Look_Begin(std::string const &) override { return(!Busy); }
		virtual bool Look_Take(PackLookType & look) override { look = Look; return(Ready); }
		virtual void Look_End(void) override {}
		virtual void Choose_Game(std::string const & folder) override { Chosen = "[" + folder + "]"; }
		virtual std::string Keep_Both(void) override { return("Pack (2)"); }
		virtual std::uint64_t Free_Space(std::string & disk) override { disk = "E:"; return(Room); }
		virtual bool Unpack_Begin(void) override { Unpacking = true; return(true); }
		virtual void Cancel(void) override { Cancelled = true; }
		virtual ModInstallStateType Install_State(void) override { ModInstallStateType state; state.Busy = true; state.Percent = 40; return(state); }
		virtual bool Take_Result(ModInstallResultType & result) override { result = Done; return(Ended); }
		virtual std::string Running_Game(void) override { return(Running); }

		PackLookType Look;
		ModInstallResultType Done;
		std::string Chosen;
		std::string Running;
		std::uint64_t Room = 1ull << 40;
		bool Busy = false;
		bool Ready = true;
		bool Ended = false;
		bool Unpacking = false;
		bool Cancelled = false;
};

PackGameChoiceType const Yuri{"", "Yuri's Revenge", true};
PackGameChoiceType const Omega{"MentalOmega", "Mental Omega", true};
PackGameChoiceType const Gone{"Other", "Other Game", false};


FakeServiceClass Sample(void)
{
	FakeServiceClass service;
	service.Look.Name = "Pack";
	service.Look.Games = {Yuri};
	service.Look.Known = {Yuri, Omega, Gone};
	service.Look.Bytes = 3ull << 30;
	service.Look.LeftOut = 4;
	service.Done.Result = ModInstallResultType::DONE;
	service.Done.Name = "Pack";
	service.Done.Folder = "Pack";
	return(service);
}


void Press(UIPackInstallPresenterClass & window, int button)
{
	window.Execute(UIIntent{"button", button, std::string()});
}


void Test_No_Question(void)
{
	FakeServiceClass service = Sample();
	service.Ready = false;
	UIPackInstallPresenterClass window(service, "pack.zip");
	window.Refresh();
	Check(window.State.Working && !service.Unpacking, "the window waits for the look");
	service.Ready = true;
	window.Refresh();
	Check(service.Unpacking && service.Chosen == "[]" && window.State.Working && window.State.Games.empty(), "a pack that fits one installed game is unpacked at once");
	window.Refresh();
	Check(window.State.Percent == 40 && !window.Result.has_value(), "the bar follows the install");
	service.Ended = true;
	window.Refresh();
	Check(window.Installed && window.Result.has_value() && window.Folder == "Pack" && window.LeftOut == 4 && !window.Restart, "the window closes by itself");
}


void Test_Which_Game(void)
{
	FakeServiceClass service = Sample();
	service.Look.Games = {Yuri, Omega};
	UIPackInstallPresenterClass window(service, "pack.zip");
	window.Refresh();
	Check(!service.Unpacking && window.State.Games.size() == 2 && window.State.Games[1].Label == "Mental Omega", "two games that fit are a question");
	window.Execute(UIIntent{"ok", 0, std::string()});
	Check(!window.Result.has_value(), "Enter answers nothing there");
	window.Execute(UIIntent{"game", 1, std::string()});
	Check(service.Unpacking && service.Chosen == "[MentalOmega]" && window.State.Games.empty() && !window.ForRunning, "the game chosen is taken");

	FakeServiceClass fits = Sample();
	fits.Look.Games.clear();
	fits.Look.FitsRunning = true;
	fits.Running = "mentalomega";
	UIPackInstallPresenterClass known(fits, "pack.zip");
	known.Refresh();
	Check(fits.Unpacking && fits.Chosen == "[MentalOmega]" && known.ForRunning, "maps the running game knows every object of are for that game");

	FakeServiceClass unknown = Sample();
	unknown.Look.Games.clear();
	UIPackInstallPresenterClass asked(unknown, "pack.zip");
	asked.Refresh();
	Check(asked.State.Games.size() == 2, "a pack that fits no game offers every installed one");

	FakeServiceClass one = Sample();
	one.Look.Games = {Omega, Gone};
	UIPackInstallPresenterClass only(one, "pack.zip");
	only.Refresh();
	Check(one.Unpacking && one.Chosen == "[MentalOmega]", "one installed game of two that fit needs no question");

	FakeServiceClass named = Sample();
	named.Look.Games = {Omega};
	named.Look.Named = true;
	UIPackInstallPresenterClass stays(named, "pack.zip");
	stays.Refresh();
	Check(named.Unpacking && named.Chosen.empty(), "a game the pack names itself is left as it is");
}


void Test_Questions(void)
{
	FakeServiceClass service = Sample();
	service.Look.Games = {Gone};
	service.Look.Exists = true;
	service.Room = 1ull << 30;
	UIPackInstallPresenterClass window(service, "pack.zip");
	window.Refresh();
	Check(window.State.Title == "Other Game is missing" && window.State.Buttons.size() == 2, "a missing game is asked about first");
	Press(window, 0);
	Check(window.State.Title == "Already installed" && window.State.Buttons.size() == 3, "then a pack of that name");
	Press(window, 1);
	Check(window.State.Title == "Too little space" && window.State.Text == "Pack (2) needs 3.0 GB. Drive E: has 1.0 GB free.", "then the space");
	Press(window, 0);
	Check(!service.Unpacking && window.State.Title == "Too little space", "trying again looks at the disk again");
	service.Room = 4ull << 30;
	Press(window, 0);
	Check(service.Unpacking, "with room it goes on");
	service.Ended = true;
	window.Refresh();
	Check(window.Result.has_value() && !window.ForRunning && !window.Restart, "no restart is offered for a game that is not there");

	for (int question = 0; question < 3; question++) {
		FakeServiceClass each = Sample();
		each.Look.Games = {question == 0 ? Gone : Yuri};
		each.Look.Exists = question == 1;
		each.Room = question == 2 ? 1 : 1ull << 40;
		UIPackInstallPresenterClass stopped(each, "pack.zip");
		stopped.Refresh();
		stopped.Execute(UIIntent{"cancel", 0, std::string()});
		Check(stopped.Result.has_value() && !each.Unpacking && !stopped.Installed, "Escape at a question installs nothing");
	}
}


void Test_Other_Game(void)
{
	FakeServiceClass service = Sample();
	service.Look.Games = {Omega};
	service.Ended = true;
	UIPackInstallPresenterClass window(service, "pack.zip");
	window.Refresh();
	window.Refresh();
	Check(window.Installed && !window.Result.has_value() && window.State.Buttons.size() == 2 && window.State.Buttons[0].Label == "Restart now", "a pack for another game offers that game");
	Press(window, 0);
	Check(window.Result.has_value() && window.Restart, "and starts it");
}


void Test_Failures(void)
{
	FakeServiceClass service = Sample();
	service.Look.Error = "No missions in it.";
	UIPackInstallPresenterClass window(service, "pack.zip");
	window.Refresh();
	Check(window.State.Text == "No missions in it." && window.State.Buttons.size() == 1 && !window.Result.has_value(), "a file without a pack says why");
	window.Execute(UIIntent{"ok", 0, std::string()});
	Check(window.Result.has_value() && !window.Installed, "and closes");

	UIPackInstallPresenterClass quiet(service, "pack.zip", true);
	quiet.Refresh();
	Check(quiet.Result.has_value() && quiet.NoPack, "a caller that installs other mods too is told without a word");

	FakeServiceClass stopped = Sample();
	UIPackInstallPresenterClass stop(stopped, "pack.zip");
	stop.Refresh();
	stop.Execute(UIIntent{"cancel", 0, std::string()});
	Check(stopped.Cancelled && !stop.Result.has_value(), "Stop waits for the install to clean up");
	stopped.Ended = true;
	stopped.Done.Result = ModInstallResultType::CANCELLED;
	stop.Refresh();
	Check(stop.Result.has_value() && !stop.Installed, "and then closes");

	FakeServiceClass failed = Sample();
	failed.Ended = true;
	failed.Done.Result = ModInstallResultType::FAILED;
	failed.Done.Error = "The disk is full.";
	UIPackInstallPresenterClass fail(failed, "pack.zip");
	fail.Refresh();
	fail.Refresh();
	Check(!fail.Installed && fail.State.Text == "The disk is full.", "a failed install gives its reason");

	FakeServiceClass busy = Sample();
	busy.Busy = true;
	UIPackInstallPresenterClass wait(busy, "pack.zip");
	wait.Refresh();
	Check(!wait.State.Working && !busy.Unpacking, "a running install comes first");
}

}


int main(void)
{
	Test_No_Question();
	Test_Which_Game();
	Test_Questions();
	Test_Other_Game();
	Test_Failures();

	std::printf("%d of %d checks passed\n", Checked - Failures, Checked);
	return(Failures == 0 ? 0 : 1);
}

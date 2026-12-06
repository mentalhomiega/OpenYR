/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Scratch folders for the unit-test harnesses.
 *
 * ctest runs harnesses side by side, and several agents run ctest at once, so a harness that
 * writes under a fixed name in the temporary folder can collide with another run of itself or
 * of a harness that picked the same name. Every harness takes its scratch space from here: the
 * name carries the process id and the start time, so it is the harness's own for the whole run.
 ******************************************************************************/

#pragma once

#include <chrono>
#include <filesystem>
#include <string>

#ifdef _WIN32
#include <process.h>
#define TEST_SCRATCH_PROCESS_ID _getpid()
#else
#include <unistd.h>
#define TEST_SCRATCH_PROCESS_ID getpid()
#endif

namespace TestScratch
{

/// A text that no other run of any harness shares: the process id and the start time of the run.
inline std::string Run_Id(void)
{
	static std::string const id = std::to_string(TEST_SCRATCH_PROCESS_ID) + "-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
	return(id);
}

/// A new empty folder in the temporary folder that belongs to this run. The caller removes it when done.
inline std::filesystem::path Folder(std::string const & name)
{
	std::filesystem::path const folder = std::filesystem::temp_directory_path() / ("openyr-test-" + name + "-" + Run_Id());
	std::error_code error;
	std::filesystem::remove_all(folder, error);
	std::filesystem::create_directories(folder, error);
	return(folder);
}


/// The path of a file in the temporary folder that belongs to this run, for a harness that needs only one file. The caller removes it.
inline std::filesystem::path File(std::string const & name)
{
	return(std::filesystem::temp_directory_path() / ("openyr-test-" + Run_Id() + "-" + name));
}

}

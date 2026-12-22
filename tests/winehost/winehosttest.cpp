/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Checks that Wine is told apart from Windows, and that Direct3D 12 and Vulkan never start on it unless a player asks.

#include "rendererorder.h"
#include "winehost.h"

#include <cstdio>
#include <cstring>
#include <vector>

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	if (!condition) {
		Failures++;
	}
	std::printf("%s: %s\n", condition ? "ok" : "FAIL", what);
}


void Check_Host(void)
{
	bool const wine = GetProcAddress(GetModuleHandleA("ntdll.dll"), "wine_get_version") != nullptr;
	std::printf("System: %s\n", wine ? Wine_Description() : "Windows");
	Check(Running_On_Wine() == wine, "Wine is recognised by its ntdll");
	Check(wine ? std::strncmp(Wine_Description(), "Wine ", 5) == 0 : Wine_Description()[0] == '\0', "the description names Wine, and nothing on Windows");
}


void Check_Order(void)
{
	using Order = std::vector<BackendRenderer>;
	Check(Wine_Renderer_Order(BACKEND_RENDERER_AUTO) == Order{BACKEND_RENDERER_D3D11, BACKEND_RENDERER_OPENGL}, "Auto tries Direct3D 11, then OpenGL");
	Check(Wine_Renderer_Order(BACKEND_RENDERER_D3D11) == Order{BACKEND_RENDERER_D3D11, BACKEND_RENDERER_OPENGL}, "Direct3D 11 falls back on OpenGL");
	Check(Wine_Renderer_Order(BACKEND_RENDERER_OPENGL) == Order{BACKEND_RENDERER_OPENGL, BACKEND_RENDERER_D3D11}, "OpenGL falls back on Direct3D 11");
	Check(Wine_Renderer_Order(BACKEND_RENDERER_VULKAN) == Order{BACKEND_RENDERER_VULKAN, BACKEND_RENDERER_D3D11, BACKEND_RENDERER_OPENGL}, "Vulkan starts only when asked for");
	Check(Wine_Renderer_Order(BACKEND_RENDERER_D3D12) == Order{BACKEND_RENDERER_D3D12, BACKEND_RENDERER_D3D11, BACKEND_RENDERER_OPENGL}, "Direct3D 12 starts only when asked for");
}

}


int main(void)
{
	Check_Host();
	Check_Order();
	return(Failures == 0 ? 0 : 1);
}

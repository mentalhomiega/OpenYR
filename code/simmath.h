/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <cmath>

#if defined(_MSC_VER) && defined(_M_X64)
#include <math.h>
#endif


// The Microsoft x64 runtime chooses between two implementations of sin, cos, tan, atan, atan2,
// exp, log and pow when the program starts, by whether the CPU has FMA3, and their results can
// differ in the last bit. Simulation code truncates those results to integers, so two machines
// could disagree on a coordinate or facing. Turning FMA3 off makes every x64 machine use the same
// implementation. Call this before any simulation maths runs, in the game and in test programs.
inline void Sim_Math_Init()
{
#if defined(_MSC_VER) && defined(_M_X64)
	_set_FMA3_enable(0);
#endif
}


// Every simulation call into the C runtime's maths goes through the functions below, so the
// implementation behind them can be swapped in one place, for example for a build on a platform
// whose runtime rounds differently. They take and return the same types as the std:: functions
// they wrap, so a call routed through one gives the same bits as before. tests/simmath and the
// simmathlint test enforce this (cmake/CheckSimMath.cmake).
template<class T> [[nodiscard]] inline auto Sim_Sin(T x) { return std::sin(x); }
template<class T> [[nodiscard]] inline auto Sim_Cos(T x) { return std::cos(x); }
template<class T> [[nodiscard]] inline auto Sim_Tan(T x) { return std::tan(x); }
template<class T> [[nodiscard]] inline auto Sim_Asin(T x) { return std::asin(x); }
template<class T> [[nodiscard]] inline auto Sim_Acos(T x) { return std::acos(x); }
template<class T> [[nodiscard]] inline auto Sim_Atan(T x) { return std::atan(x); }
template<class T> [[nodiscard]] inline auto Sim_Sinh(T x) { return std::sinh(x); }
template<class T> [[nodiscard]] inline auto Sim_Cosh(T x) { return std::cosh(x); }
template<class T> [[nodiscard]] inline auto Sim_Tanh(T x) { return std::tanh(x); }
template<class T> [[nodiscard]] inline auto Sim_Sqrt(T x) { return std::sqrt(x); }
template<class T> [[nodiscard]] inline auto Sim_Exp(T x) { return std::exp(x); }
template<class T> [[nodiscard]] inline auto Sim_Exp2(T x) { return std::exp2(x); }
template<class T> [[nodiscard]] inline auto Sim_Log(T x) { return std::log(x); }
template<class T> [[nodiscard]] inline auto Sim_Log2(T x) { return std::log2(x); }
template<class T> [[nodiscard]] inline auto Sim_Log10(T x) { return std::log10(x); }
template<class T> [[nodiscard]] inline auto Sim_Cbrt(T x) { return std::cbrt(x); }
template<class A, class B> [[nodiscard]] inline auto Sim_Atan2(A a, B b) { return std::atan2(a, b); }
template<class A, class B> [[nodiscard]] inline auto Sim_Pow(A a, B b) { return std::pow(a, b); }
template<class A, class B> [[nodiscard]] inline auto Sim_Hypot(A a, B b) { return std::hypot(a, b); }

// Single-precision forms: the arguments are converted to float and the result is a float, as with
// the C runtime's sinf family.
[[nodiscard]] inline float Sim_Sinf(float x) { return std::sin(x); }
[[nodiscard]] inline float Sim_Cosf(float x) { return std::cos(x); }
[[nodiscard]] inline float Sim_Tanf(float x) { return std::tan(x); }
[[nodiscard]] inline float Sim_Asinf(float x) { return std::asin(x); }
[[nodiscard]] inline float Sim_Acosf(float x) { return std::acos(x); }
[[nodiscard]] inline float Sim_Atanf(float x) { return std::atan(x); }
[[nodiscard]] inline float Sim_Sqrtf(float x) { return std::sqrt(x); }
[[nodiscard]] inline float Sim_Atan2f(float a, float b) { return std::atan2(a, b); }
[[nodiscard]] inline float Sim_Powf(float a, float b) { return std::pow(a, b); }

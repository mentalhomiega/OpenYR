/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


#pragma once

#include <climits>


/*
 * The arithmetic of the scenario variables, in the order Phobos numbers it for its trigger actions, trigger events and
 * team script lines. Every machine of a match has to get the same number, so a sum too large wraps around, and an
 * operation without a result, such as a division by zero, leaves the variable as it is.
 */
namespace MapVariables
{
	constexpr int OPERATION_COUNT = 12;
	constexpr int COMPARISON_COUNT = 6;

	constexpr bool Is_Operation(int operation)
	{
		return(operation >= 0 && operation < OPERATION_COUNT);
	}

	// Set, add, subtract, multiply, divide, remainder, shift left, shift right, not, exclusive or, or, and.
	constexpr int Operate(int operation, int value, int operand)
	{
		unsigned const left = (unsigned)value;
		unsigned const right = (unsigned)operand;
		switch (operation) {
			case 0: return(operand);
			case 1: return((int)(left + right));
			case 2: return((int)(left - right));
			case 3: return((int)(left * right));
			case 4: return((operand == 0 || (value == INT_MIN && operand == -1)) ? value : value / operand);
			case 5: return(operand == 0 ? value : (operand == -1 ? 0 : value % operand));
			case 6: return((int)(left << (right & 31)));
			case 7: return(value >> (right & 31));
			case 8: return(~value);
			case 9: return(value ^ operand);
			case 10: return(value | operand);
			case 11: return(value & operand);
			default: return(value);
		}
	}

	// Greater, less, equal, greater or equal, less or equal, and any bit in common.
	constexpr bool Compare(int comparison, int value, int operand)
	{
		switch (comparison) {
			case 0: return(value > operand);
			case 1: return(value < operand);
			case 2: return(value == operand);
			case 3: return(value >= operand);
			case 4: return(value <= operand);
			case 5: return((value & operand) != 0);
			default: return(false);
		}
	}
}

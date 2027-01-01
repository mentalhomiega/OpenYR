/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
#pragma once

#include <memory>


/*
 * A member that lives outside its object, so that the header of the object does not need the definition of the member's class.
 * It always exists, and a copy of the object has its own.
 */
template<class T>
class Boxed
{
	public:
		Boxed(void) : Value(std::make_unique<T>()) {}
		Boxed(Boxed const & that) : Value(std::make_unique<T>(*that.Value)) {}

		Boxed & operator = (Boxed const & that)
		{
			*Value = *that.Value;
			return(*this);
		}

		T * operator -> (void) {return(Value.get());}
		T const * operator -> (void) const {return(Value.get());}
		T & operator * (void) {return(*Value);}
		T const & operator * (void) const {return(*Value);}

	private:
		std::unique_ptr<T> Value;
};

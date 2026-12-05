/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The two inverse transforms of Bink audio, with the scaling FFmpeg's old rdft.c (DFT_C2R) and dct.c
// (DCT_III) give them.

#pragma once

#include <complex>
#include <vector>


class BinkTransformClass
{
	public:
		// size is a power of two from 16 to 65536.
		bool Init(int size);

		// data holds size values: the DC term, the term at half the sample rate, then the real and
		// imaginary part of each term between. On return it holds size samples:
		// x[t] = c0/2 + c1/2 (-1)^t + sum over k from 1 to size/2-1 of (c[2k] cos(2 pi k t/size) + c[2k+1] sin(2 pi k t/size)).
		void Inverse_Rdft(float * data);

		// A DCT-III of size values in place: x[t] = 2/size (c0/2 + sum over k from 1 of c[k] cos(pi k (t+1/2)/size)).
		void Inverse_Dct(float * data);

	private:
		void Inverse_Fft(std::vector<std::complex<double>> & values) const;

		int Size = 0;
		std::vector<std::complex<double>> Twiddles;
		std::vector<std::complex<double>> Work;
};

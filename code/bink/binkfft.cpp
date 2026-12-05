/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "bink/binkfft.h"

#include <cmath>
#include <utility>

namespace
{

constexpr double PI = 3.14159265358979323846;

}


bool BinkTransformClass::Init(int size)
{
	if (size < 16 || size > 65536 || (size & (size - 1)) != 0) {
		return(false);
	}
	Size = size;

	// The DCT runs an FFT of twice the size, so the table covers that.
	int const fft = size * 2;
	Twiddles.resize(fft / 2);
	for (int i = 0; i < fft / 2; i++) {
		double const angle = 2.0 * PI * i / fft;
		Twiddles[i] = std::complex<double>(std::cos(angle), std::sin(angle));
	}
	return(true);
}


// An unscaled inverse DFT, sum of X[k] e^(2 pi i k t / n), of a power of two up to twice Size.
void BinkTransformClass::Inverse_Fft(std::vector<std::complex<double>> & values) const
{
	int const n = (int)values.size();
	for (int i = 1, j = 0; i < n; i++) {
		int bit = n >> 1;
		for (; j & bit; bit >>= 1) {
			j ^= bit;
		}
		j ^= bit;
		if (i < j) {
			std::swap(values[i], values[j]);
		}
	}
	int const table = Size * 2;
	for (int length = 2; length <= n; length <<= 1) {
		int const step = table / length;
		int const half = length / 2;
		for (int start = 0; start < n; start += length) {
			for (int k = 0; k < half; k++) {
				std::complex<double> const odd = values[start + k + half] * Twiddles[(std::size_t)k * step];
				values[start + k + half] = values[start + k] - odd;
				values[start + k] += odd;
			}
		}
	}
}


void BinkTransformClass::Inverse_Rdft(float * data)
{
	int const n = Size;
	Work.assign(n, std::complex<double>(0.0, 0.0));
	Work[0] = 0.5 * data[0];
	Work[n / 2] = 0.5 * data[1];
	for (int k = 1; k < n / 2; k++) {
		std::complex<double> const value(0.5 * data[2 * k], -0.5 * data[2 * k + 1]);
		Work[k] = value;
		Work[n - k] = std::conj(value);
	}
	Inverse_Fft(Work);
	for (int t = 0; t < n; t++) {
		data[t] = (float)Work[t].real();
	}
}


void BinkTransformClass::Inverse_Dct(float * data)
{
	int const n = Size;
	Work.assign((std::size_t)n * 2, std::complex<double>(0.0, 0.0));
	for (int k = 0; k < n; k++) {
		double const weight = k == 0 ? 0.5 : 1.0;
		double const angle = PI * k / (2.0 * n);
		Work[k] = weight * data[k] * std::complex<double>(std::cos(angle), std::sin(angle));
	}
	Inverse_Fft(Work);
	for (int t = 0; t < n; t++) {
		data[t] = (float)(2.0 / n * Work[t].real());
	}
}

/*
 *	Copyright (c) 2024-2026, Signaloid.
 *
 *	Permission is hereby granted, free of charge, to any person obtaining a copy
 *	of this software and associated documentation files (the "Software"), to deal
 *	in the Software without restriction, including without limitation the rights
 *	to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 *	copies of the Software, and to permit persons to whom the Software is
 *	furnished to do so, subject to the following conditions:
 *
 *	The above copyright notice and this permission notice shall be included in all
 *	copies or substantial portions of the Software.
 *
 *	THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 *	IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 *	FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 *	AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 *	LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 *	OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 *	SOFTWARE.
 */

#include <math.h>
#include <stddef.h>
#include <uxhw.h>
#include "common-models.h"


/*
 *	Abramowitz & Stegun (1964), "Handbook of Mathematical Functions",
 *	formula 26.2.23. Rational approximation to the inverse of the
 *	standard normal CDF. Constants below are from that formula.
 */
static const double kInvNormC0  = 2.515517;
static const double kInvNormC1  = 0.802853;
static const double kInvNormC2  = 0.010328;
static const double kInvNormD1  = 1.432788;
static const double kInvNormD2  = 0.189269;
static const double kInvNormD3  = 0.001308;

double
inverseNormalCDF(double p)
{
	double  t;
	double  numerator;
	double  denominator;
	double  result;

	/*
	 *	For p > 0.5, use symmetry: Phi^{-1}(p) = -Phi^{-1}(1-p).
	 *	Abramowitz & Stegun 26.2.23 approximates the upper tail.
	 */
	if (p >= 0.5)
	{
		t = sqrt(-2.0 * log(1.0 - p));
	}
	else
	{
		t = sqrt(-2.0 * log(p));
	}

	numerator   = kInvNormC0 + t * (kInvNormC1 + t * kInvNormC2);
	denominator = 1.0 + t * (kInvNormD1 + t * (kInvNormD2 + t * kInvNormD3));
	result      = t - numerator / denominator;

	if (p >= 0.5)
	{
		return result;
	}
	else
	{
		return -result;
	}
}


/*
 *	LogNormal distribution sampled in terms of its natural mean and standard
 *	deviation rather than the log-scale (mu, sigma). The transform
 *	  sigma^2 = log(1 + (stddev/mean)^2)
 *	  mu      = log(mean) - sigma^2 / 2
 *	follows Aitchison & Brown (1957), "The Lognormal Distribution", Cambridge,
 *	and is the standard way to parameterise a LogNormal by its natural
 *	moments. The sample is drawn with `UxHwDoubleLognormalDist`, which gives
 *	a distribution on the Signaloid platform and one random sample in the
 *	native Monte Carlo build.
 */
double
sampleLognormalFromMeanStd(double mean, double stddev)
{
	const double    coefficientOfVariationSquared   = (stddev * stddev) / (mean * mean);
	const double    logScaleVariance                = log(1.0 + coefficientOfVariationSquared);
	const double    logScaleSigma                   = sqrt(logScaleVariance);
	const double    logScaleMu = log(mean) - 0.5 * logScaleVariance;

	return UxHwDoubleLognormalDist(logScaleMu, logScaleSigma);
}


double
createUndecidedSpin(void)
{
	double  samples[kCommonModelsSpinSampleCount];
	size_t  ii;

	/*
	 *	Alternate +1 and -1 to create a 50/50 distributional spin.
	 *	`UxHwDoubleDistFromSamples()` builds the distribution from these
	 *	samples.
	 */
	for (ii = 0; ii < kCommonModelsSpinSampleCount; ii++)
	{
		samples[ii] = (ii % 2 == 0) ? 1.0 : -1.0;
	}

	return UxHwDoubleDistFromSamples(samples, kCommonModelsSpinSampleCount);
}


/*
 *	Standard Ising Hamiltonian:
 *	H = -sum_{(i,j) in edges} J_{ij} * sigma_i * sigma_j
 *	    -sum_{i} h_i * sigma_i
 *
 *	Baxter (1982), "Exactly Solved Models in Statistical Mechanics", Ch. 1.
 */
double
computeIsingHamiltonian(
	const double *  spins,
	size_t          numSpins,
	const size_t *  edgeSrc,
	const size_t *  edgeDst,
	const double *  couplings,
	size_t          numEdges,
	const double *  fields)
{
	double  energy = 0.0;
	size_t  ii;

	(void) numSpins;

	for (ii = 0; ii < numEdges; ii++)
	{
		energy -= couplings[ii] * spins[edgeSrc[ii]] * spins[edgeDst[ii]];
	}

	if (fields != NULL)
	{
		for (ii = 0; ii < numSpins; ii++)
		{
			energy -= fields[ii] * spins[ii];
		}
	}

	return energy;
}

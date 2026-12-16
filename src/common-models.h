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

#pragma once

#include <stddef.h>

/**
 *	@brief	Number of samples used to build distributional spins via
 *		`UxHwDoubleDistFromSamples()`.
 */
enum
{
	kCommonModelsSpinSampleCount = 100,
};

/**
 *	@brief	Compute the inverse of the standard normal CDF (probit function).
 *
 *	Uses the rational approximation from Abramowitz & Stegun (1964),
 *	Handbook of Mathematical Functions, formula 26.2.23. Accurate to
 *	approximately 4.5e-4 absolute error.
 *
 *	@param	p	: Probability in (0, 1).
 *	@return	double	: z such that Phi(z) = p.
 */
double
inverseNormalCDF(double p);

/**
 *	@brief	Sample from a LogNormal distribution given its natural mean E[X]
 *		and standard deviation sqrt(Var[X]).
 *
 *	The LogNormal log-scale parameters are derived from the natural moments
 *	using the standard transform
 *	  sigma^2 = log(1 + (stddev / mean)^2)
 *	  mu      = log(mean) - sigma^2 / 2
 *	(Aitchison & Brown (1957), "The Lognormal Distribution", Cambridge.)
 *	The sample is then drawn via `UxHwDoubleLognormalDist(mu, sigma)`.
 *
 *	@param	mean	: Target natural mean E[X] (must be > 0).
 *	@param	stddev	: Target natural standard deviation (must be >= 0).
 *	@return	double	: A sample from LogNormal with the requested natural moments.
 */
double
sampleLognormalFromMeanStd(double mean, double stddev);

/**
 *	@brief	Create an undecided Ising spin as a distributional value.
 *
 *	Produces a uniform mixture of +1 and -1 by constructing
 *	`kCommonModelsSpinSampleCount` alternating samples and wrapping
 *	them via `UxHwDoubleDistFromSamples()`.
 *
 *	@return	double	: A distributional spin taking values {-1, +1}.
 */
double
createUndecidedSpin(void);

/**
 *	@brief	Compute the Ising Hamiltonian for a given spin configuration.
 *
 *	H = -sum_{edges} J_{ij} * sigma_i * sigma_j  -  sum_{spins} h_i * sigma_i
 *
 *	This is the standard Ising Hamiltonian; see e.g. Baxter (1982),
 *	"Exactly Solved Models in Statistical Mechanics", Ch. 1.
 *
 *	@param	spins		: Array of spin values (+1 or -1, or distributional).
 *	@param	numSpins	: Number of spins.
 *	@param	edgeSrc		: Array of source spin indices for each edge.
 *	@param	edgeDst		: Array of destination spin indices for each edge.
 *	@param	couplings	: Array of coupling strengths J_{ij} for each edge.
 *	@param	numEdges	: Number of edges.
 *	@param	fields		: Array of external field strengths h_i (may be NULL for zero field).
 *	@return	double		: The Hamiltonian energy H.
 */
double
computeIsingHamiltonian(
	const double *  spins,
	size_t          numSpins,
	const size_t *  edgeSrc,
	const size_t *  edgeDst,
	const double *  couplings,
	size_t          numEdges,
	const double *  fields);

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

#include <stddef.h>
#include <stdbool.h>
#include "models.h"
#include "kernel.h"
#include "kernel-uxhw.h"
#include "kernel-monte-carlo.h"

/**
 *	@brief	One output: the model that computes it. Each model returns one
 *		output, its headline quantity.
 */
typedef struct
{
	/*
	 *	Runs the model once and returns its output.
	 */
	double (* run)(bool printOutput);
} SupplyChainOutput;

/**
 *	@brief	The outputs, in `-S` order. Keep this in step with `ModelIndex`
 *		in `models.h`.
 */
static const SupplyChainOutput kSupplyChainOutputs[kModelIndexMax] = {
	/*
	 *	`-S 0`: optimal order quantity Q* of the newsvendor model.
	 */
	[kModelIndexNewsvendor] =       {
		.run    = runNewsvendor,
	},
	/*
	 *	`-S 1`: reorder point r of the safety stock model.
	 */
	[kModelIndexSafetyStock] =      {
		.run    = runSafetyStock,
	},
	/*
	 *	`-S 2`: Hamiltonian H of the Ising model with every spin undecided.
	 */
	[kModelIndexIsingFrustration] = {
		.run    = runIsingFrustration,
	},
};

double
runSupplyChainModel(size_t outputIndex, bool printOutput)
{
	return kSupplyChainOutputs[outputIndex].run(printOutput);
}

void
calculateOutputUxHw(
	const KernelParameters *    parameters,
	size_t                      outputSelect,
	double *                    outputVariables)
{
	/*
	 *	`outputSelect == kModelIndexMax` selects all outputs, else only the
	 *	selected one. The argument parser has already rejected values above
	 *	`kModelIndexMax`.
	 */
	if (outputSelect == kModelIndexMax)
	{
		calculateSupplyChainOutputsUxHw(0, kModelIndexMax, parameters->printOutput, outputVariables);
	}
	else
	{
		calculateSupplyChainOutputsUxHw(outputSelect, outputSelect + 1, parameters->printOutput, outputVariables);
	}

	return;
}

void
calculateOutputMonteCarlo(
	const KernelParameters *    parameters,
	size_t                      outputSelect,
	size_t                      numberOfMonteCarloIterations,
	double *                    outputVariables,
	double *                    monteCarloOutputSamples)
{
	/*
	 *	The argument parser rejects Monte Carlo mode with all outputs
	 *	selected, so exactly one output is selected here.
	 */
	(void) parameters;

	calculateSupplyChainOutputMonteCarlo(
		outputSelect,
		numberOfMonteCarloIterations,
		outputVariables,
		monteCarloOutputSamples
	);

	return;
}

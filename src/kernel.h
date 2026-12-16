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

#include <stdlib.h>
#include <stdbool.h>
#include "models.h"

/**
 *	@brief	Kernel parameters. The caller populates them, so the kernels do
 *		not depend on the demo's command-line arguments. The models take
 *		no input data, so the only parameter is whether they print their
 *		intermediate results.
 */
typedef struct
{
	/*
	 *	If true, each model prints its intermediate results to `stdout`.
	 *	False in JSON output mode and in Monte Carlo mode.
	 */
	bool printOutput;
} KernelParameters;

/**
 *	@brief	Evaluate one model once and return its output. Both kernels call
 *		this. In the UxHw kernel the model inputs are distributions, and in
 *		the Monte Carlo kernel each call draws one sample of every input.
 *
 *	@param	outputIndex	: The output to compute, below `kModelIndexMax`.
 *	@param	printOutput	: If true, the model prints its intermediate results.
 *	@return	double		: The output of the model.
 */
double
runSupplyChainModel(size_t outputIndex, bool printOutput);

/**
 *	@brief	UxHw-mode calculation kernel. Runs each selected model once.
 *		With distribution-enabled inputs, one run produces the full output
 *		distribution. Writes the result of each selected model into
 *		`outputVariables`.
 *
 *	@param	parameters	: The kernel parameters.
 *	@param	outputSelect	: Which model to run, or `kModelIndexMax` for all.
 *	@param	outputVariables	: Array of size `kModelIndexMax` to fill.
 */
void
calculateOutputUxHw(
	const KernelParameters *    parameters,
	size_t                      outputSelect,
	double *                    outputVariables);

/**
 *	@brief	Monte Carlo calculation kernel. Runs the single selected model
 *		`numberOfMonteCarloIterations` times and stores the
 *		result of each run in `monteCarloOutputSamples`.
 *
 *	@param	parameters			: The kernel parameters.
 *	@param	outputSelect			: Which model to run.
 *	@param	numberOfMonteCarloIterations	: Number of Monte Carlo iterations.
 *	@param	outputVariables			: Array of size `kModelIndexMax` to fill with the last sample.
 *	@param	monteCarloOutputSamples		: Array of `numberOfMonteCarloIterations` doubles to fill.
 */
void
calculateOutputMonteCarlo(
	const KernelParameters *    parameters,
	size_t                      outputSelect,
	size_t                      numberOfMonteCarloIterations,
	double *                    outputVariables,
	double *                    monteCarloOutputSamples);

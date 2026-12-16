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

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include "common.h"
#include "utilities.h"
#include "models.h"
#include "kernel.h"

/**
 *	@brief	Short names used as CSV column headers when writing output distributions.
 */
static const char * kModelOutputNames[kModelIndexMax] = {
	[kModelIndexNewsvendor]         = "newsvendor",
	[kModelIndexSafetyStock]        = "safetyStock",
	[kModelIndexIsingFrustration]   = "isingFrustration",
};

int
main(int argc, char *  argv[])
{
	CommandLineArguments            arguments = (CommandLineArguments) { 0 };
	double                          outputVariables[kModelIndexMax]     = { 0 };
	const kOutputVariableTypeIndex  outputVariableTypes[kModelIndexMax] = {
		[kModelIndexNewsvendor]         = kOutputVariableTypeDistribution,
		[kModelIndexSafetyStock]        = kOutputVariableTypeDistribution,
		[kModelIndexIsingFrustration]   = kOutputVariableTypeDistribution,
	};
	double *                        monteCarloOutputSamples         = NULL;
	MeanAndVariance                 monteCarloOutputMeanAndVariance = { 0 };
	clock_t                         start                   = 0;
	clock_t                         end                     = 0;
	double                          cpuTimeUsedInSeconds    = 0.0;

	if (getCommandLineArguments(argc, argv, &arguments) != kCommonConstantReturnTypeSuccess)
	{
		return EXIT_FAILURE;
	}

	/*
	 *	Allocate `monteCarloOutputSamples` if in Monte Carlo mode.
	 */
	if (arguments.common.isMonteCarloMode)
	{
		monteCarloOutputSamples = (double *) checkedMalloc(
			arguments.common.numberOfMonteCarloIterations * sizeof(double),
			__FILE__,
			__LINE__
		);
	}

	if (arguments.common.isTimingEnabled)
	{
		start = clock();
	}

	/*
	 *	Dispatch to the mode-specific kernel. The Monte Carlo loop lives inside
	 *	`calculateOutputMonteCarlo`. UxHw mode runs the selected model(s) once inside
	 *	`calculateOutputUxHw`.
	 */
	if (arguments.common.isMonteCarloMode)
	{
		calculateOutputMonteCarlo(
			&arguments.kernelParameters,
			arguments.common.outputSelect,
			arguments.common.numberOfMonteCarloIterations,
			outputVariables,
			monteCarloOutputSamples
		);

		/*
		 *	Approximate the cost of the third phase of Monte Carlo (post-processing),
		 *	by calculating the mean and variance.
		 */
		monteCarloOutputMeanAndVariance = calculateMeanAndVarianceOfDoubleSamples(
			monteCarloOutputSamples,
			arguments.common.numberOfMonteCarloIterations
		);
		outputVariables[arguments.common.outputSelect] = monteCarloOutputMeanAndVariance.mean;
	}
	else
	{
		calculateOutputUxHw(
			&arguments.kernelParameters,
			arguments.common.outputSelect,
			outputVariables
		);
	}

	if (arguments.common.isTimingEnabled)
	{
		end = clock();
		cpuTimeUsedInSeconds = ((double) (end - start)) / CLOCKS_PER_SEC;
	}

	/*
	 *	Emit the result distribution(s) via the shared common helpers.
	 */
	if (arguments.common.isOutputJSONMode)
	{
		printJSONFormattedOutput(
			&arguments.common,
			monteCarloOutputSamples,
			outputVariables,
			kModelDescriptions,
			kModelIndexMax,
			"Model output",
			outputVariableTypes
		);
	}
	else
	{
		printHumanConsumableOutput(
			&arguments.common,
			kModelIndexMax,
			outputVariables,
			kModelNames,
			kModelDescriptions,
			monteCarloOutputSamples,
			outputVariableTypes
		);
	}

	if (arguments.common.isTimingEnabled)
	{
		printf("\nCPU time used: %lf seconds\n", cpuTimeUsedInSeconds);
	}

	/*
	 *	Save Monte Carlo data to "data.out" if in Monte Carlo mode.
	 *	Optionally write the (non-MC) result distributions to a CSV file.
	 */
	if (arguments.common.isMonteCarloMode)
	{
		saveMonteCarloDoubleDataToDataDotOutFile(
			monteCarloOutputSamples,
			(uint64_t) (cpuTimeUsedInSeconds * 1000000),
			arguments.common.numberOfMonteCarloIterations
		);
	}
	else if (arguments.common.isWriteToFileEnabled)
	{
		size_t  outputSelectLowerBound;
		size_t  outputSelectUpperBound;

		determineIndexRangeOfSelectedOutputs(
			&arguments.common,
			kModelIndexMax,
			&outputSelectLowerBound,
			&outputSelectUpperBound
		);

		if (writeOutputDoubleDistributionsToCSV(
				arguments.common.outputFilePath,
				&outputVariables[outputSelectLowerBound],
				&kModelOutputNames[outputSelectLowerBound],
				outputSelectUpperBound - outputSelectLowerBound
		))
		{
			fprintf(stderr, "Error: Could not write to output CSV file \"%s\".\n", arguments.common.outputFilePath);

			return EXIT_FAILURE;
		}
	}

	free(monteCarloOutputSamples);

	return EXIT_SUCCESS;
}

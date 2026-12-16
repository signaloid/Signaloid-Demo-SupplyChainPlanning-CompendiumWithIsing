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
#include <stdlib.h>
#include <string.h>
#include "utilities.h"
#include "common.h"


void
printUsage(void)
{
	size_t ii;

	fprintf(stderr, "Supply Chain Uncertainty Quantification Compendium (with Ising Models)\n");
	fprintf(stderr, "\n");
	printCommonUsage();
	fprintf(stderr, "\n");
	fprintf(stderr, "Models (select with -S <index>):\n");

	for (ii = 0; ii < kModelIndexMax; ii++)
	{
		fprintf(stderr, "  -S %zu : %-30s  %s\n", ii, kModelNames[ii], kModelDescriptions[ii]);
	}

	fprintf(stderr, "\n");

	return;
}


/**
 *	@brief	Set the default values for the command line arguments.
 *
 *	@param	arguments	: command line arguments pointer.
 *	@return			: `kCommonConstantReturnTypeSuccess` if successful, else `kCommonConstantReturnTypeError`.
 */
static CommonConstantReturnType
setDefaultCommandLineArguments(CommandLineArguments * arguments)
{
	if (arguments == NULL)
	{
		fprintf(stderr, "Error: The provided pointer to arguments is NULL.\n");

		return kCommonConstantReturnTypeError;
	}

	/*
	 *	Older GCC versions have a bug which gives a spurious warning for the C universal zero
	 *	initializer `{0}`. Any workaround makes the code less portable or prevents the common code
	 *	from adding new fields to the `CommonCommandLineArguments` struct. Therefore, we surpress
	 *	this warning.
	 *
	 *	See https://gcc.gnu.org/bugzilla/show_bug.cgi?id=53119.
	 */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-braces"
	*arguments = (CommandLineArguments) {
		.common             = (CommonCommandLineArguments) { 0 },
		.kernelParameters   = (KernelParameters) {
			.printOutput = true,
		},
	};
#pragma GCC diagnostic pop

	return kCommonConstantReturnTypeSuccess;
}


CommonConstantReturnType
getCommandLineArguments(int argc, char *  argv[], CommandLineArguments *  arguments)
{
	if (arguments == NULL)
	{
		fprintf(stderr, "Error: The provided pointer to arguments is NULL.\n");

		return kCommonConstantReturnTypeError;
	}

	if (setDefaultCommandLineArguments(arguments) != kCommonConstantReturnTypeSuccess)
	{
		return kCommonConstantReturnTypeError;
	}

	DemoOption options[] = {
		{ 0 },
	};

	if (parseArgs(argc, argv, &arguments->common, options) != kCommonConstantReturnTypeSuccess)
	{
		fprintf(stderr, "Error: Parsing command line arguments failed.\n");
		printUsage();

		return kCommonConstantReturnTypeError;
	}

	if (arguments->common.isHelpEnabled)
	{
		printUsage();

		exit(EXIT_SUCCESS);
	}

	/*
	 *	If no output is selected, set `outputSelect` to `kModelIndexMax`.
	 *	This triggers `determineIndexRangeOfSelectedOutputs()` to return the
	 *	full range so that all models run sequentially.
	 */
	if (!arguments->common.isOutputSelected)
	{
		arguments->common.outputSelect = kModelIndexMax;
	}

	/*
	 *	Validate model selection (-S flag).
	 *	Valid range is 0 to kModelIndexMax-1 for a single model,
	 *	or kModelIndexMax to run all models.
	 */
	if (arguments->common.outputSelect > kModelIndexMax)
	{
		fprintf(stderr, "Error: Invalid model selection. Use -S 0 through -S %d.\n", kModelIndexMax - 1);
		printUsage();

		return kCommonConstantReturnTypeError;
	}

	/*
	 *	When running all models, Monte Carlo mode is not supported (MC samples
	 *	belong to a single model's output distribution).
	 */
	if (arguments->common.outputSelect == kModelIndexMax && arguments->common.isMonteCarloMode)
	{
		fprintf(stderr, "Error: Please select a single model (-S) when in Monte Carlo mode.\n");

		return kCommonConstantReturnTypeError;
	}

	/*
	 *	Reading inputs from a CSV file is not supported, since the models take
	 *	no input data.
	 */
	if (arguments->common.isInputFromFileEnabled)
	{
		fprintf(stderr, "Error: Reading inputs from a CSV file is not supported.\n");

		return kCommonConstantReturnTypeError;
	}

	if (arguments->common.isVerbose)
	{
		fprintf(stderr, "Warning: Verbose mode not supported. Continuing in non-verbose mode.\n");
	}

	/*
	 *	The models print their intermediate results only in non-JSON UxHw mode.
	 */
	arguments->kernelParameters.printOutput = !arguments->common.isOutputJSONMode && !arguments->common.isMonteCarloMode;

	return kCommonConstantReturnTypeSuccess;
}

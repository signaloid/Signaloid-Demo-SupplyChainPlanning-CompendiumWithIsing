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

#include <stdbool.h>

/**
 *	@brief	Model selection indices for the `-S` flag.
 */
typedef enum
{
	kModelIndexNewsvendor       = 0,
	kModelIndexSafetyStock      = 1,
	kModelIndexIsingFrustration = 2,
	kModelIndexMax              = 3,
} ModelIndex;

/**
 *	@brief	Short human-readable names for each model. Defined in `models.c`.
 */
extern const char * kModelNames[kModelIndexMax];

/**
 *	@brief	One-line descriptions for each model. Defined in `models.c`.
 */
extern const char * kModelDescriptions[kModelIndexMax];

/**
 *	@brief	Run the newsvendor model (Model 0).
 *
 *	@param	printOutput	: If true, print the model's intermediate results to `stdout`.
 *	@return	double		: Optimal order quantity Q*.
 */
double
runNewsvendor(bool printOutput);

/**
 *	@brief	Run the safety stock model (Model 1).
 *
 *	@param	printOutput	: If true, print the model's intermediate results to `stdout`.
 *	@return	double		: Reorder point r.
 */
double
runSafetyStock(bool printOutput);

/**
 *	@brief	Run the Ising frustration model (Model 2).
 *
 *	@param	printOutput	: If true, print the model's intermediate results to `stdout`.
 *	@return	double		: Hamiltonian energy (all-undecided case).
 */
double
runIsingFrustration(bool printOutput);

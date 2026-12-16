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
#include <math.h>
#include <float.h>
#include <uxhw.h>
#include "common.h"
#include "common-models.h"
#include "models.h"


/*
 *	Ising Frustration Model (Model 2)
 *	==================================
 *
 *	A small frustrated Ising model on 6 spins with 9 edges.
 *	Demonstrates distributional spins and frustration counting.
 *
 *	References:
 *	  Toulouse (1977), "Theory of the frustration effect in spin glasses",
 *	    Communications on Physics 2, pp. 115-119.
 *	  Baxter (1982), "Exactly Solved Models in Statistical Mechanics",
 *	    Academic Press.
 */


/*
 *	Graph topology: 6 spins, 9 edges.
 *	Forms two triangles sharing an edge, creating frustration.
 *
 *	Topology:
 *	  0 --(-1)-- 1 --(-1)-- 2
 *	  |  \               /  |
 *	 (-1) (+1)       (+1) (-1)
 *	  |      \     /      |
 *	  3 --(-1)-- 4 --(-1)-- 5
 */
enum
{
	kIsingFrustNumSpins = 6,
	kIsingFrustNumEdges = 9,
};

static const size_t kIsingFrustEdgeSrc[kIsingFrustNumEdges] = {
	0, 1, 0, 0, 3, 1, 2, 4, 2
};
static const size_t kIsingFrustEdgeDst[kIsingFrustNumEdges] = {
	1, 2, 3, 4, 4, 4, 4, 5, 5
};

/*
 *	Coupling strengths J_{ij}.
 *	Antiferromagnetic (negative) couplings create frustration on odd cycles.
 *	Toulouse (1977): a plaquette is frustrated iff the product of its
 *	couplings is negative.
 */
static const double kIsingFrustCouplings[kIsingFrustNumEdges] = {
	-1.0, -1.0, -1.0, +1.0, -1.0, +1.0, +1.0, -1.0, -1.0
};

/*
 *	External fields h_i (small bias on spins 0 and 5).
 */
static const double kIsingFrustFields[kIsingFrustNumSpins] = {
	0.1, 0.0, 0.0, 0.0, 0.0, -0.1
};


/**
 *	@brief	Count frustrated triangles in the graph.
 *
 *	A triangle (i,j,k) is frustrated iff J_{ij} * J_{jk} * J_{ik} < 0.
 *	Toulouse (1977).
 *
 *	@param	edgeSrc		: Source indices.
 *	@param	edgeDst		: Destination indices.
 *	@param	couplings	: Coupling strengths.
 *	@param	numEdges	: Number of edges.
 *	@param	numSpins	: Number of spins.
 *	@return	size_t		: Number of frustrated triangles.
 */
static size_t
countFrustratedTriangles(
	const size_t *  edgeSrc,
	const size_t *  edgeDst,
	const double *  couplings,
	size_t          numEdges,
	size_t          numSpins)
{
	size_t  count = 0;
	size_t  ii;
	size_t  jj;
	size_t  kk;
	double  adj[kIsingFrustNumSpins][kIsingFrustNumSpins];

	(void) numSpins;

	/*
	 *	Build adjacency matrix.
	 */
	for (ii = 0; ii < kIsingFrustNumSpins; ii++)
	{
		for (jj = 0; jj < kIsingFrustNumSpins; jj++)
		{
			adj[ii][jj] = 0.0;
		}
	}

	for (ii = 0; ii < numEdges; ii++)
	{
		adj[edgeSrc[ii]][edgeDst[ii]]   = couplings[ii];
		adj[edgeDst[ii]][edgeSrc[ii]]   = couplings[ii];
	}

	/*
	 *	Enumerate all triangles (i < j < k) and check frustration.
	 */
	for (ii = 0; ii < kIsingFrustNumSpins; ii++)
	{
		for (jj = ii + 1; jj < kIsingFrustNumSpins; jj++)
		{
			if (adj[ii][jj] == 0.0)
			{
				continue;
			}

			for (kk = jj + 1; kk < kIsingFrustNumSpins; kk++)
			{
				if (adj[jj][kk] != 0.0 && adj[ii][kk] != 0.0)
				{
					if (adj[ii][jj] * adj[jj][kk] * adj[ii][kk] < 0.0)
					{
						count++;
					}
				}
			}
		}
	}

	return count;
}


double
runIsingFrustration(bool printOutput)
{
	double  spins[kIsingFrustNumSpins];
	double  energy;
	double  energyAllDown;
	double  energyAllUp;
	double  energyPartial;
	double  groundStateEnergy;
	double  bestEnergy;
	size_t  bestConfig;
	double  currentSpins[kIsingFrustNumSpins];
	size_t  frustratedCount;
	size_t  config;
	size_t  totalConfigs;
	size_t  ii;

	/*
	 *	Count frustrated triangles.
	 *	Toulouse (1977): frustration is a topological property of the
	 *	coupling signs on closed loops.
	 */
	frustratedCount = countFrustratedTriangles(
		kIsingFrustEdgeSrc,
		kIsingFrustEdgeDst,
		kIsingFrustCouplings,
		kIsingFrustNumEdges,
		kIsingFrustNumSpins
	);

	/*
	 *	Case 1: All undecided spins.
	 *	Each spin is a distributional 50/50 mixture of +1 and -1.
	 *	Arithmetic on these distributional values carries the dependence
	 *	between terms that share a spin.
	 */
	for (ii = 0; ii < kIsingFrustNumSpins; ii++)
	{
		spins[ii] = createUndecidedSpin();
	}

	energy = computeIsingHamiltonian(
		spins, kIsingFrustNumSpins,
		kIsingFrustEdgeSrc, kIsingFrustEdgeDst,
		kIsingFrustCouplings, kIsingFrustNumEdges,
		kIsingFrustFields
	);

	/*
	 *	Case 2: Partial lock — spins 0,1,2 locked to +1, rest undecided.
	 *	Demonstrates conditional distributional computation.
	 */
	spins[0]        = 1.0;
	spins[1]        = 1.0;
	spins[2]        = 1.0;
	spins[3]        = createUndecidedSpin();
	spins[4]        = createUndecidedSpin();
	spins[5]        = createUndecidedSpin();
	energyPartial   = computeIsingHamiltonian(
		spins, kIsingFrustNumSpins,
		kIsingFrustEdgeSrc, kIsingFrustEdgeDst,
		kIsingFrustCouplings, kIsingFrustNumEdges,
		kIsingFrustFields
	);

	/*
	 *	Case 3: All spins -1.
	 */
	for (ii = 0; ii < kIsingFrustNumSpins; ii++)
	{
		spins[ii] = -1.0;
	}

	energyAllDown = computeIsingHamiltonian(
		spins, kIsingFrustNumSpins,
		kIsingFrustEdgeSrc, kIsingFrustEdgeDst,
		kIsingFrustCouplings, kIsingFrustNumEdges,
		kIsingFrustFields
	);

	/*
	 *	Case 4: All spins +1.
	 */
	for (ii = 0; ii < kIsingFrustNumSpins; ii++)
	{
		spins[ii] = 1.0;
	}

	energyAllUp = computeIsingHamiltonian(
		spins, kIsingFrustNumSpins,
		kIsingFrustEdgeSrc, kIsingFrustEdgeDst,
		kIsingFrustCouplings, kIsingFrustNumEdges,
		kIsingFrustFields
	);

	/*
	 *	Brute-force ground state search over 2^6 = 64 configurations.
	 *	Exhaustive enumeration is tractable for a graph this small.
	 */
	totalConfigs    = (size_t) 1 << kIsingFrustNumSpins;
	bestEnergy      = DBL_MAX;
	bestConfig      = 0;

	for (config = 0; config < totalConfigs; config++)
	{
		for (ii = 0; ii < kIsingFrustNumSpins; ii++)
		{
			currentSpins[ii] = (config & ((size_t) 1 << ii)) ? 1.0 : -1.0;
		}

		groundStateEnergy = computeIsingHamiltonian(
			currentSpins, kIsingFrustNumSpins,
			kIsingFrustEdgeSrc, kIsingFrustEdgeDst,
			kIsingFrustCouplings, kIsingFrustNumEdges,
			kIsingFrustFields
		);

		if (groundStateEnergy < bestEnergy)
		{
			bestEnergy  = groundStateEnergy;
			bestConfig  = config;
		}
	}

	if (printOutput)
	{
		printf("=== Ising Frustration Model ===\n");
		printf("  Graph: %d spins, %d edges\n", kIsingFrustNumSpins, kIsingFrustNumEdges);
		printf("  Frustrated triangles  = %zu\n", frustratedCount);
		printf("\n");

		printf("  Case 1 (all undecided):  H = %lf\n", energy);
		printf("  Case 2 (partial lock):   H = %lf\n", energyPartial);
		printf("  Case 3 (all -1):         H = %lf\n", energyAllDown);
		printf("  Case 4 (all +1):         H = %lf\n", energyAllUp);
		printf("\n");

		printf(
			"  Ground state (brute force, 2^%d = %zu configs):\n",
			kIsingFrustNumSpins, totalConfigs
		);
		printf("    Best energy         = %lf\n", bestEnergy);
		printf("    Best config (bits)  = ");

		for (ii = 0; ii < kIsingFrustNumSpins; ii++)
		{
			printf("%+.0f ", (bestConfig & ((size_t) 1 << ii)) ? 1.0 : -1.0);
		}

		printf("\n");

		printf("    Frustration gap     = %lf\n", energyAllDown - bestEnergy);
		printf("\n");
	}

	/*
	 *	Return the distributional Hamiltonian from the all-undecided case.
	 *	We need to recompute since `spins` was overwritten.
	 */
	for (ii = 0; ii < kIsingFrustNumSpins; ii++)
	{
		spins[ii] = createUndecidedSpin();
	}

	return computeIsingHamiltonian(
		spins, kIsingFrustNumSpins,
		kIsingFrustEdgeSrc, kIsingFrustEdgeDst,
		kIsingFrustCouplings, kIsingFrustNumEdges,
		kIsingFrustFields
	);
}

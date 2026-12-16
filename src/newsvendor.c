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
#include <uxhw.h>
#include "common.h"
#include "common-models.h"
#include "models.h"


/*
 *	Newsvendor Model (Model 0)
 *	==========================
 *
 *	The classical single-period newsvendor problem determines the optimal
 *	order quantity Q* that maximises expected profit when demand is uncertain.
 *
 *	Input parameterisation
 *	----------------------
 *	The Zipkin formulation is well-defined only on the economic regime
 *	  p > c > v
 *	(selling price strictly exceeds unit cost, which strictly exceeds salvage
 *	value). Sampling p, c, v as independent Gaussians is the textbook
 *	starting point but leaks vanishing probability mass into the arbitrage
 *	region {v > c}, which produces NaN in the closed-form Q* via
 *	`inverseNormalCDF(CR)` for CR outside (0, 1).
 *
 *	We therefore parameterise the inputs structurally and positively:
 *	  unitCost  ~ LogNormal(mean = 10,  stddev = 1.0)
 *	  margin    ~ LogNormal(mean = 15,  stddev = 2.0)    (= sellingPrice - unitCost)
 *	  discount  ~ LogNormal(mean =  5,  stddev = 0.5)    (= unitCost - salvageValue)
 *	  sellingPrice = unitCost + margin                   (> unitCost a.s.)
 *	  salvageValue = unitCost - discount                 (< unitCost a.s.)
 *	With LogNormal support strictly on (0, infinity), p > c > v holds for every
 *	sample. The critical ratio reduces to
 *	  CR = margin / (margin + discount) in (0, 1) strictly,
 *	so `inverseNormalCDF(CR)` is always evaluated on its valid domain.
 *
 *	LogNormal at low coefficient of variation reduces to Gaussian shape, so
 *	the marginal distributions of p, c, v are close to the original
 *	parameterisation; the price for strict positivity is that p and v become
 *	statistically correlated with c (which is the economically realistic
 *	pass-through behaviour anyway).
 *
 *	References:
 *	  Arrow, Harris & Marschak (1951), "Optimal Inventory Policy",
 *	    Econometrica 19(3), pp. 250-272.
 *	  Zipkin (2000), "Foundations of Inventory Management".
 *	  Silver, Pyke & Thomas (2017), "Inventory and Production Management
 *	    in Supply Chains", 4th ed.
 *	  Aitchison & Brown (1957), "The Lognormal Distribution", Cambridge
 *	    University Press (natural-moment parameterisation).
 */


/*
 *	Unit cost: positive procurement cost per unit.
 *	Aitchison & Brown (1957): LogNormal is the standard distribution for
 *	non-negative price-like quantities; at coefficient of variation 0.1 the
 *	distribution is essentially Gaussian in shape.
 */
static const double kNewsvendorUnitCostMean     = 10.0;
static const double kNewsvendorUnitCostStdDev   = 1.0;

/*
 *	Margin = sellingPrice - unitCost. LogNormal keeps the margin strictly
 *	positive, which structurally enforces p > c. At mean 15 and stddev 2
 *	the natural CV is ~0.13, so the marginal distribution of margin is
 *	near-Gaussian and the resulting sellingPrice mean is 25 as before.
 */
static const double kNewsvendorMarginMean   = 15.0;
static const double kNewsvendorMarginStdDev = 2.0;

/*
 *	Discount = unitCost - salvageValue. LogNormal keeps the discount
 *	strictly positive, which structurally enforces v < c. At mean 5 and
 *	stddev 0.5 the natural CV is 0.1, near-Gaussian. The implied salvage
 *	value has mean 5 (10 - 5) as before. Note: v can in principle be
 *	negative in a vanishingly small tail (interpretable as a disposal
 *	cost), which the Zipkin formula handles without issue.
 */
static const double kNewsvendorDiscountMean     = 5.0;
static const double kNewsvendorDiscountStdDev   = 0.5;

/*
 *	Demand distribution parameters; represents seasonal product demand.
 *	Gaussian demand is the standard newsvendor example; Zipkin (2000).
 */
static const double kNewsvendorDemandMean   = 1000.0;
static const double kNewsvendorDemandStdDev = 200.0;

/*
 *	Profit evaluation range: Q from 600 to 1400 in steps of 100.
 *	This spans roughly mean ± 2 sigma of demand.
 */
static const double kNewsvendorProfitQStart = 600.0;
static const double kNewsvendorProfitQEnd   = 1400.0;
static const double kNewsvendorProfitQStep  = 100.0;


/**
 *	@brief	Evaluate profit for a given order quantity and demand realisation.
 *
 *	Profit = p * min(Q, D) + v * max(Q - D, 0) - c * Q
 *
 *	Arrow et al. (1951); Zipkin (2000).
 *
 *	@param	sellingPrice	: Selling price per unit (p).
 *	@param	unitCost	: Cost per unit ordered (c).
 *	@param	salvageValue	: Salvage value per unsold unit (v).
 *	@param	demand		: Demand realisation (D).
 *	@param	orderQuantity	: Order quantity (Q).
 *	@return	double		: Profit.
 */
static double
evaluateProfit(
	double  sellingPrice,
	double  unitCost,
	double  salvageValue,
	double  demand,
	double  orderQuantity)
{
	/*
	 *	Written with `fmin` and `fmax` rather than a branch on the demand,
	 *	so that a distributional demand gives the profit distribution over
	 *	both cases.
	 */
	const double    sold    = fmin(demand, orderQuantity);
	const double    unsold  = fmax(orderQuantity - demand, 0.0);

	return sellingPrice * sold + salvageValue * unsold - unitCost * orderQuantity;
}


double
runNewsvendor(bool printOutput)
{
	double  unitCost;
	double  margin;
	double  discount;
	double  sellingPrice;
	double  salvageValue;
	double  demand;
	double  criticalRatio;
	double  optimalQ;
	double  q;

	/*
	 *	Sample unit cost from a LogNormal distribution. Procurement cost is
	 *	a strictly positive quantity; the LogNormal also captures the mild
	 *	right-skew typical of commodity-price spikes.
	 *	Silver, Pyke & Thomas (2017).
	 */
	unitCost = sampleLognormalFromMeanStd(kNewsvendorUnitCostMean, kNewsvendorUnitCostStdDev);

	/*
	 *	Sample the markup `margin = sellingPrice - unitCost` from a LogNormal.
	 *	Positive support on margin enforces p > c structurally.
	 */
	margin          = sampleLognormalFromMeanStd(kNewsvendorMarginMean, kNewsvendorMarginStdDev);
	sellingPrice    = unitCost + margin;

	/*
	 *	Sample the markdown `discount = unitCost - salvageValue` from a
	 *	LogNormal. Positive support on discount enforces v < c structurally.
	 */
	discount        = sampleLognormalFromMeanStd(kNewsvendorDiscountMean, kNewsvendorDiscountStdDev);
	salvageValue    = unitCost - discount;

	/*
	 *	Sample demand from a Gaussian distribution.
	 *	Gaussian demand is the standard assumption; Zipkin (2000).
	 */
	demand = UxHwDoubleGaussDist(kNewsvendorDemandMean, kNewsvendorDemandStdDev);

	/*
	 *	Compute the critical fractile ratio.
	 *	Zipkin (2000):
	 *	  CR = (p - c) / (p - v) = margin / (margin + discount)
	 *	With margin > 0 and discount > 0 by construction, CR is in (0, 1)
	 *	strictly, so `inverseNormalCDF(CR)` below is always evaluated on
	 *	its valid domain.
	 *
	 *	The ratio is written as 1 / (1 + discount / margin), in which each
	 *	of the two independent inputs appears once and everything after
	 *	the division is a function of one value. The form (p - c) / (p - v)
	 *	uses unitCost and margin twice each, in a numerator and denominator
	 *	that share inputs; a runtime that treats values sharing an input as
	 *	fully correlated does not cancel unitCost there. The two forms are
	 *	the same quantity.
	 */
	criticalRatio = 1.0 / (1.0 + (discount / margin));

	/*
	 *	Compute Q* = mu_D + sigma_D * Phi^{-1}(CR).
	 *	Zipkin (2000), for Gaussian demand.
	 *	Abramowitz & Stegun (1964), formula 26.2.23, provides Phi^{-1}.
	 */
	optimalQ = kNewsvendorDemandMean + kNewsvendorDemandStdDev * inverseNormalCDF(criticalRatio);

	if (printOutput)
	{
		/*
		 *	Compute all the profit values before printing them, and take
		 *	the first moment of the profit at Q* once before the print
		 *	block.
		 */
		double  profits[16];
		double  profitAtOptimalQ;
		size_t  pi;

		for (pi = 0, q = kNewsvendorProfitQStart; q <= kNewsvendorProfitQEnd; q += kNewsvendorProfitQStep, pi++)
		{
			profits[pi] = evaluateProfit(sellingPrice, unitCost, salvageValue, demand, q);
		}

		profitAtOptimalQ = evaluateProfit(sellingPrice, unitCost, salvageValue, demand, optimalQ);

		(void) UxHwDoubleNthMoment(profitAtOptimalQ, 1);

		printf("=== Newsvendor Model ===\n");
		printf("  Selling price p       = %lf\n", sellingPrice);
		printf("  Unit cost c           = %lf\n", unitCost);
		printf("  Salvage value v       = %lf\n", salvageValue);
		printf("  Demand D              = %lf\n", demand);
		printf("  Critical ratio CR     = %lf\n", criticalRatio);
		printf("  Optimal Q*            = %lf\n", optimalQ);
		printf("\n");

		printf("  Profit evaluation (Q -> Profit):\n");

		for (pi = 0, q = kNewsvendorProfitQStart; q <= kNewsvendorProfitQEnd; q += kNewsvendorProfitQStep, pi++)
		{
			printf("    Q = %7.0lf  ->  Profit = %lf\n", q, profits[pi]);
		}

		printf("    Q = Q* (%7.0lf) -> Profit = %lf\n", optimalQ, profitAtOptimalQ);
		printf("\n");
	}

	return optimalQ;
}

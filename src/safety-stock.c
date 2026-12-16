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
 *	Safety Stock Model (Model 1)
 *	============================
 *
 *	Computes reorder point and safety stock under stochastic demand and
 *	lead time. Demand per period is Gaussian; lead time follows a Gamma
 *	distribution to capture the right-skewed nature of shipping delays.
 *
 *	References:
 *	  Zipkin (2000), "Foundations of Inventory Management".
 *	  Song (1994), "The Effect of Lead Time Uncertainty in a Simple
 *	    Stochastic Inventory Model", Management Science 40(5).
 *	  Chopra & Meindl (2019), "Supply Chain Management", 7th ed.
 */


/*
 *	Demand per period: daily demand in units.
 *	Gaussian represents aggregate of many small independent orders.
 */
static const double kSafetyStockDemandMean      = 100.0;
static const double kSafetyStockDemandStdDev    = 20.0;

/*
 *	Lead time in days. Gamma(shape=4, scale=1.5) gives mean=6, var=9.
 *	Gamma distribution captures right-skewed shipping delays; see
 *	Song (1994).
 */
static const double kSafetyStockLeadTimeShape   = 4.0;
static const double kSafetyStockLeadTimeScale   = 1.5;

/*
 *	Ordering cost per order (fixed) and holding cost per unit per period.
 *	Used for the EOQ calculation.
 */
static const double kSafetyStockOrderingCost    = 500.0;
static const double kSafetyStockHoldingCost     = 2.0;

/*
 *	Service levels for the sensitivity table.
 *	Chopra & Meindl (2019) discuss the trade-off between service level and
 *	safety stock.
 */
enum
{
	kSafetyStockNumServiceLevels = 6,
};

static const double kSafetyStockServiceLevels[kSafetyStockNumServiceLevels] = { 0.90, 0.95, 0.97, 0.99, 0.995, 0.999 };

/*
 *	Default service level (95%) for the primary reorder-point calculation.
 */
static const double kSafetyStockDefaultServiceLevel = 0.95;


double
runSafetyStock(bool printOutput)
{
	double  demandPerDay;
	double  leadTime;
	double  demandDuringLeadTime;
	double  eoq;
	double  classicalMeanDLT;
	double  classicalVarDLT;
	double  classicalStdDLT;
	double  classicalSafetyStock;
	double  classicalReorderPoint;
	double  zDefault;
	double  reorderPoint;
	double  safetyStock;
	double  zLevel;
	double  rLevel;
	double  ssLevel;
	size_t  ii;

	/*
	 *	Sample daily demand from a Gaussian distribution.
	 *	Gaussian is appropriate for aggregate demand from many customers;
	 *	Zipkin (2000).
	 */
	demandPerDay = UxHwDoubleGaussDist(kSafetyStockDemandMean, kSafetyStockDemandStdDev);

	/*
	 *	Sample lead time from a Gamma distribution.
	 *	Gamma captures the right-skewed nature of supplier lead times;
	 *	Song (1994) studies the effect of lead time variability. The
	 *	UxHw Gamma constructor takes the shape `k` and scale `theta`
	 *	directly.
	 */
	leadTime = UxHwDoubleGammaDist(kSafetyStockLeadTimeShape, kSafetyStockLeadTimeScale);

	/*
	 *	Demand during lead time is the product D_L = d * L. With
	 *	distributional inputs, the product carries the distributions of
	 *	both factors.
	 */
	demandDuringLeadTime = demandPerDay * leadTime;

	/*
	 *	Classical variance decomposition for comparison.
	 *	Var(D_L) = E[L] * Var(d) + E[d]^2 * Var(L)
	 *	Zipkin (2000); Chopra & Meindl (2019).
	 */
	classicalMeanDLT    = kSafetyStockDemandMean * (kSafetyStockLeadTimeShape * kSafetyStockLeadTimeScale);
	classicalVarDLT     = (kSafetyStockLeadTimeShape * kSafetyStockLeadTimeScale)
	                      * (kSafetyStockDemandStdDev * kSafetyStockDemandStdDev)
	                      + (kSafetyStockDemandMean * kSafetyStockDemandMean)
	                      * (kSafetyStockLeadTimeShape * kSafetyStockLeadTimeScale * kSafetyStockLeadTimeScale);
	classicalStdDLT = sqrt(classicalVarDLT);

	/*
	 *	EOQ (Economic Order Quantity).
	 *	Classic Wilson formula: Q* = sqrt(2 * K * d / h).
	 *	Zipkin (2000).
	 */
	eoq = sqrt(2.0 * kSafetyStockOrderingCost * kSafetyStockDemandMean / kSafetyStockHoldingCost);

	/*
	 *	Reorder point at the default service level.
	 *	r = E[D_L] + z_alpha * sigma_{D_L}
	 *	Zipkin (2000).
	 */
	zDefault                = inverseNormalCDF(kSafetyStockDefaultServiceLevel);
	classicalSafetyStock    = zDefault * classicalStdDLT;
	classicalReorderPoint   = classicalMeanDLT + classicalSafetyStock;

	/*
	 *	Distributional reorder point: the classical safety stock added to
	 *	the distribution of D_L.
	 */
	safetyStock     = zDefault * classicalStdDLT;
	reorderPoint    = demandDuringLeadTime + safetyStock;

	if (printOutput)
	{
		printf("=== Safety Stock Model ===\n");
		printf("  Demand per day d      = %lf\n", demandPerDay);
		printf("  Lead time L           = %lf days\n", leadTime);
		printf("  Demand during LT D_L  = %lf\n", demandDuringLeadTime);
		printf("\n");

		printf("  Classical variance decomposition:\n");
		printf("    E[D_L]              = %lf\n", classicalMeanDLT);
		printf("    Var(D_L)            = %lf\n", classicalVarDLT);
		printf("    StdDev(D_L)         = %lf\n", classicalStdDLT);
		printf("    Safety stock (95%%)  = %lf\n", classicalSafetyStock);
		printf("    Reorder point r     = %lf\n", classicalReorderPoint);
		printf("\n");

		printf("  EOQ = %lf\n", eoq);
		printf("\n");

		printf("  UxHw reorder point    = %lf\n", reorderPoint);
		printf("\n");

		/*
		 *	Sensitivity table at multiple service levels.
		 *	Chopra & Meindl (2019).
		 */
		printf("  Service level sensitivity (classical):\n");
		printf("    %-12s  %-12s  %-12s  %-12s\n", "SL", "z", "SS", "r");

		for (ii = 0; ii < kSafetyStockNumServiceLevels; ii++)
		{
			zLevel  = inverseNormalCDF(kSafetyStockServiceLevels[ii]);
			ssLevel = zLevel * classicalStdDLT;
			rLevel  = classicalMeanDLT + ssLevel;
			printf(
				"    %-12.3lf  %-12.4lf  %-12.2lf  %-12.2lf\n",
				kSafetyStockServiceLevels[ii], zLevel, ssLevel, rLevel
			);
		}

		printf("\n");
	}

	return reorderPoint;
}

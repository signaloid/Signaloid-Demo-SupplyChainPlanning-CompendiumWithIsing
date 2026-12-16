[<img src="https://assets.signaloid.io/add-to-signaloid-cloud-logo-dark-latest.png#gh-dark-mode-only" alt="[Add to signaloid.io]" height="30">](https://signaloid.io/repositories?connect=https://github.com/signaloid/Signaloid-Demo-SupplyChainPlanning-CompendiumWithIsing#gh-dark-mode-only)
[<img src="https://assets.signaloid.io/add-to-signaloid-cloud-logo-light-latest.png#gh-light-mode-only" alt="[Add to signaloid.io]" height="30">](https://signaloid.io/repositories?connect=https://github.com/signaloid/Signaloid-Demo-SupplyChainPlanning-CompendiumWithIsing#gh-light-mode-only)

# Supply Chain Compendium with Ising Models

Three small models, a newsvendor order quantity, a safety stock reorder point and a frustrated Ising Hamiltonian, each with inputs given as distributions and each evaluated as a full output distribution.

## Overview

Supply chain decisions are taken before the demand, the lead time or the prices are known. A single number, such as the expected reorder point, hides how far the real requirement can move and in which direction. This application implements three classical models whose inputs are distributions, and reports the distribution of each model's headline quantity:

- The newsvendor model, with distributions for the unit cost, margin, discount and demand.
- The safety stock model, with distributions for the daily demand and the lead time.
- A frustrated Ising model on six spins, with every spin undecided.

When running on the Signaloid UxHw acceleration platform, the application carries each input as a distribution and evaluates each model once, with no sampling loop. The same source code also runs natively as a Monte Carlo simulation, using the UxHw® compatibility layer with the GNU Scientific Library (GSL).

### Features

This application calculates:
- **Newsvendor optimal order quantity**: The order quantity $Q^*$ that maximizes the expected profit for one selling season, when the prices and the demand are distributions.
- **Safety stock reorder point**: The reorder point $r$ that covers the demand during a lead time given as a distribution, at a 95 percent service level.
- **Ising Hamiltonian**: The energy $H$ of a frustrated six-spin Ising model with every spin an undecided 50/50 mixture of $-1$ and $+1$. One evaluation gives the energy distribution over all 64 spin configurations.

Without `-M`, each model also prints its intermediate results, such as the profit at order quantities from 600 to 1,400, the classical variance decomposition and service level table, and the Ising energy for fixed spin configurations.

## Getting started

### Cloning the repository

The correct way to clone this repository to get the submodules is:
```sh
git clone --recursive git@github.com:signaloid/Signaloid-Demo-SupplyChainPlanning-CompendiumWithIsing.git
```

If you forgot to clone with `--recursive` and end up with empty submodule directories, you can remedy this with:
```sh
git submodule update --init
```

## Running on Signaloid Cloud Developer Platform

To run this application on the [Signaloid Cloud Developer Platform](https://signaloid.io), you need a Signaloid account. You can sign up using [this link](https://get.signaloid.io).

Once you have an account, click the "add to signaloid.io" button at the top of this README to connect this repository to the platform and run the application.

### Choosing a core

The default core, a C0Pro Rome core at precision 64 with `Basic` dependency tracking, gives accurate results for every output. These results were checked against a native Monte Carlo reference with 100,000 samples and, where one exists, against the exact value:

| Core type | Outputs it supports |
|---|---|
| Mercury | All. The means and standard deviations are within about 1 percent of Monte Carlo from precision 32 up. |
| Rome (dependency tracking `None` or `Basic`) | All. At precision 64 the means match Monte Carlo and the variances are within about 1 percent. |
| Athens (dependency tracking `Basic`) | All, with the same accuracy as Rome. |
| Athens (dependency tracking `None`) | `-S 1` and `-S 2`. For `-S 0` the variance reads about 28 percent low. |
| Europa, Jupiter | Not evaluated. |

Every output is accurate on Mercury, on Rome, and on Athens with `Basic` dependency tracking. Avoid Athens without dependency tracking for `-S 0`.

## Running locally

You can compile and run this application locally as a native Monte Carlo implementation using GSL to generate samples.

### Prerequisites

The native build needs GNU Make, a C compiler, and GSL.

On Linux (Debian/Ubuntu):
```bash
sudo apt-get install -y build-essential libgsl-dev
```

On macOS, install the Xcode Command Line Tools and then install GSL with [Homebrew](https://brew.sh):
```bash
xcode-select --install
brew install gsl
```

### Compilation

From the repository root:
```bash
make local-build
```

This builds the native Monte Carlo executable `demo-native-mc` at the repository root, against the UxHw compatibility shim in `submodules/compat`. Run `make clean` to remove the build artifacts.

### Execution

Run in Monte Carlo mode with 100,000 iterations for the safety stock reorder point:
```bash
./demo-native-mc -M 100000 -S 1
```

The results are in `data.out`.
The first line has the execution time in microseconds.
The next lines have the 100,000 output samples.
Monte Carlo mode needs a single output (`-S 0` to `-S 2`).

> **Note:** Without `-M`, the native build evaluates each model once, with a *single sample* of every input from the compatibility layer, so each output and each printed intermediate result is one sample. The distributional result comes from running on the Signaloid platform. Use Monte Carlo mode (`-M N`) for a representative native result.

## Command-line options

| Short | Long | Type | Default | Description |
|-------|------|------|---------|-------------|
| `-S` | `--select-output` | int | all outputs | Select an output, 0 to 2, or 3 for all outputs. See [Outputs](#outputs) |
| `-o` | `--output` | string | - | Write the outputs to a CSV file. Not supported with `-M` |
| `-M` | `--multiple-executions` | int | 1 | Number of Monte Carlo iterations (only needed for local execution) |
| `-T` | `--time` | flag | false | Print the execution time of the kernel |
| `-j` | `--json` | flag | false | Print the outputs in JSON format |
| `-h` | `--help` | flag | false | Display the help message |

The models take no input data, so `-i` is not supported and exits with an error. The `-v` and `-b` options have no effect.

**Note**: When running on Signaloid's platform, do not set `-M`. The platform's distribution arithmetic gives the output distributions in a single execution, and `-M` selects the sample-statistics path, which would report a variance of zero.

## Outputs

| `-S` | Output | Type | Description |
|------|--------|------|-------------|
| 0 | `newsvendor` | Distribution | Optimal order quantity $Q^*$ of the newsvendor model, in units. |
| 1 | `safetyStock` | Distribution | Reorder point $r$ of the safety stock model at a 95 percent service level, in units. |
| 2 | `isingFrustration` | Distribution | Hamiltonian $H$ of the frustrated Ising model with every spin undecided. |
| 3 | All outputs (default) | | |

The output names are the CSV column headers that `-o` writes.

## Model

### Newsvendor

A retailer orders $Q$ units before a selling season with demand $D$. Each unit costs $c$, sells for $p$, and an unsold unit is salvaged for $v$. The profit is [1, 2]

$$\pi(Q, D) = p \min(Q, D) + v \max(Q - D, 0) - c\,Q$$

For Gaussian demand $D \sim \mathcal{N}(\mu_D, \sigma_D^2)$ the order quantity that maximizes the expected profit is

$$Q^* = \mu_D + \sigma_D\, \Phi^{-1}(\mathrm{CR}), \qquad \mathrm{CR} = \frac{p - c}{p - v}$$

where $\mathrm{CR}$ is the critical ratio and $\Phi^{-1}$ is the inverse of the standard normal cumulative distribution function. The formula needs $p > c > v$, so the application builds the prices from positive parts:

| Input | Distribution |
|---|---|
| Unit cost $c$ | Lognormal, mean 10, standard deviation 1 |
| Margin $p - c$ | Lognormal, mean 15, standard deviation 2 |
| Discount $c - v$ | Lognormal, mean 5, standard deviation 0.5 |
| Demand $D$ | $\mathcal{N}(1000, 200^2)$ |

The lognormal distributions are given by their mean and standard deviation, which `sampleLognormalFromMeanStd` converts to the log-scale parameters [3]. Every draw then has $p > c > v$, and the critical ratio, $\text{margin} / (\text{margin} + \text{discount})$, lies strictly between 0 and 1. The selling price and the salvage value both move with the unit cost, which is how a cost change passes through to prices.

The application returns the distribution of $Q^*$. It also prints the profit at order quantities from 600 to 1,400 and at $Q^*$, with the demand as a distribution as well.

### Safety stock

The daily demand is $d \sim \mathcal{N}(100, 20^2)$ and the lead time, in days, is $L \sim \text{Gamma}(4, 1.5)$, with shape 4 and scale 1.5, so a mean of 6 days and a right-skewed tail [4]. The demand during the lead time is the product

$$D_L = d \cdot L$$

The classical decomposition gives the safety stock at service level $\alpha$ from the moments of $D_L$ [2, 5]:

$$\mathrm{Var}(D_L) = \mathbb{E}[L]\,\mathrm{Var}(d) + \mathbb{E}[d]^2\,\mathrm{Var}(L), \qquad SS = \Phi^{-1}(\alpha)\sqrt{\mathrm{Var}(D_L)}$$

The reorder point the application returns is the distribution of $D_L$ shifted by the classical safety stock at $\alpha = 0.95$:

$$r = D_L + SS$$

It also prints the classical reorder point $\mathbb{E}[D_L] + SS$, a table of the safety stock at service levels from 90 to 99.9 percent, and the economic order quantity $\sqrt{2Kd/h}$ for an ordering cost $K = 500$ and a holding cost $h = 2$ per unit per day.

### Ising frustration

The Ising model has six spins $\sigma_i \in \{-1, +1\}$ on a graph of nine edges [6]:

$$H(\sigma) = -\sum_{(i,j)} J_{ij}\,\sigma_i \sigma_j - \sum_i h_i\,\sigma_i$$

The couplings $J_{ij}$ are $+1$ or $-1$, and a small external field $h_i$ acts on spins 0 and 5. A triangle of edges is frustrated if the product of its couplings is negative, so that no spin configuration satisfies all three edges [7]. The graph has two frustrated triangles.

In the returned output every spin is undecided, a 50/50 mixture of $-1$ and $+1$ built with `UxHwDoubleDistFromSamples`. The energy is then a distribution over all $2^6 = 64$ spin configurations, from one evaluation of $H$. The application also prints the energy with spins 0 to 2 fixed at $+1$ and the rest undecided, the energy with all spins at $-1$ and at $+1$, and the ground state found by enumerating the 64 configurations.

## Implementation details

### One model, two backends

Each model is written once, in `newsvendor.c`, `safety-stock.c` and `ising-frustration.c`, against the UxHw API, and both kernels call it:

- **Monte Carlo** (native build, GSL compatibility layer): every UxHw distribution constructor returns one random sample, so each iteration of the Monte Carlo kernel evaluates the model once.
- **Distributional** (Signaloid platform): the same calls operate on full distributions, so a single evaluation gives the distribution of each output.

The output table in `kernel.c` maps each `-S` index to the model that computes it. The profit uses `fmin` and `fmax` rather than a branch on the demand, so that the printed profit is a distribution over both the case where demand exceeds the order and the case where it does not.

## Expected results

Native Monte Carlo, 100,000 iterations, `GSL_RNG_SEED=1`:

| `-S` | Output | Mean | Standard deviation | 1st percentile | Median | 99th percentile |
|------|--------|------|------|------|------|------|
| 0 | `newsvendor` | 1,134.3 | 19.6 | 1,088.1 | 1,134.3 | 1,179.2 |
| 1 | `safetyStock` | 1,102.0 | 330.3 | 610.5 | 1,038.9 | 2,151.2 |
| 2 | `isingFrustration` | 0.000 | 2.98 | −7.2 | −0.8 | 5.2 |

**The newsvendor orders above the mean demand.** The critical ratio is about 0.75, because a lost sale costs about three times as much as an unsold unit, so $Q^*$ sits about 0.67 standard deviations of demand above 1,000. The spread of the prices moves $Q^*$ by about 20 units either way.

**The reorder point is right-skewed.** The mean, 1,102, matches the classical reorder point of 1,100, but the median is 1,039 and one lead time in a hundred needs more than 2,151 units. A long lead time multiplies the whole daily demand, so the tail is long. The variance of $D_L = d \cdot L$ is 108,000, larger than the 92,400 of the classical decomposition, which treats the demand on each day of the lead time as independent.

**The Ising energy has mean zero, but not a zero-centered shape.** $H$ takes 19 distinct values. The ground state, $-7.2$, has probability $1/64$, and more than half of the configurations have a negative energy. The mean of zero says nothing about this structure.

## Repository structure

```
.
├── README.md                    # This file
├── Makefile                     # Native Monte Carlo build (make local-build)
├── signaloid.yaml               # Signaloid platform configuration
├── src/
│   ├── main.c                   # Entry point and output handling
│   ├── kernel.c                 # Output table and kernel entry points
│   ├── kernel-uxhw.c            # UxHw kernel (one distributional evaluation)
│   ├── kernel-monte-carlo.c     # Monte Carlo kernel (one sample per iteration)
│   ├── models.c                 # Output enum, names and descriptions
│   ├── common-models.c          # Inverse normal CDF, lognormal input, Ising helpers
│   ├── newsvendor.c             # Newsvendor model
│   ├── safety-stock.c           # Safety stock model
│   ├── ising-frustration.c      # Frustrated Ising model
│   ├── utilities.c              # Command-line parsing
│   └── config.mk                # Source list for the Signaloid build
└── submodules/
    ├── common/                  # Command-line parsing and output routines
    └── compat/                  # UxHw compatibility layer for native builds
```

## References

1. K. J. Arrow, T. Harris and J. Marschak, "Optimal Inventory Policy," Econometrica 19(3), 250–272, 1951.
2. P. H. Zipkin, "Foundations of Inventory Management," McGraw-Hill, 2000.
3. J. Aitchison and J. A. C. Brown, "The Lognormal Distribution," Cambridge University Press, 1957.
4. J.-S. Song, "The Effect of Lead Time Uncertainty in a Simple Stochastic Inventory Model," Management Science 40(5), 603–613, 1994.
5. S. Chopra and P. Meindl, "Supply Chain Management: Strategy, Planning, and Operation," 7th edition, Pearson, 2019.
6. R. J. Baxter, "Exactly Solved Models in Statistical Mechanics," Academic Press, 1982.
7. G. Toulouse, "Theory of the frustration effect in spin glasses: I," Communications on Physics 2, 115–119, 1977.
8. M. Abramowitz and I. A. Stegun, "Handbook of Mathematical Functions," National Bureau of Standards, 1964. Formula 26.2.23 gives the approximation of $\Phi^{-1}$.
9. [Signaloid Developer Documentation](https://docs.signaloid.io)
10. [UxHw API Reference](https://docs.signaloid.io/docs/uxhw-api/)

## License

See [LICENSE](LICENSE).

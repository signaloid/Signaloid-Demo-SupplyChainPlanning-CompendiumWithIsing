# Source code

## main.c
Implementation of the main part of the application. It parses the command line,
runs the selected kernel and prints the outputs.

## kernel.c/h
These define the kernel inputs and the output table, which maps each `-S`
index to the model that computes it. They contain the kernel entry points
`calculateOutputUxHw()` and `calculateOutputMonteCarlo()`.

## kernel-uxhw.c/h
The UxHw kernel. It evaluates each selected model once, with no loop over
samples, so each output is a full distribution.

## kernel-monte-carlo.c/h
The Monte Carlo kernel. It evaluates the selected model once per iteration,
draws fresh inputs on every one, and stores one output sample per iteration.

## models.c/h
The output enum, and the names and descriptions of the outputs.

## common-models.c/h
The helpers the models share: the inverse normal CDF, the lognormal input
given by its mean and standard deviation, the undecided Ising spin, and the
Ising Hamiltonian.

## newsvendor.c, safety-stock.c, ising-frustration.c
The three models. Each draws its inputs, evaluates the model, optionally
prints its intermediate results, and returns its output.

## utilities.c/h
These contain utility methods for parsing, setting, and reporting
the usage of demo-specific command-line arguments of C/C++ demo applications.
These methods call similar methods from `common.c` for handling
command-line arguments common to all of our C/C++ demo applications.

## common.c/h
These contain utility methods for parsing, setting, and reporting
the usage of command-line arguments common to all of our C/C++ demo applications,
as well as other methods that we commonly use across our
C/C++ demo applications, e.g., standard methods for I/O handling. These
source files are symlinks to the original files contained in the repository
[Signaloid-Demo-CommonUtilityRoutines](https://github.com/signaloid/Signaloid-Demo-CommonUtilityRoutines)
which is included as a submodule in `submodules/common`.

## uxhw.c/h
These contain methods that implement the probabilistic versions of the methods
in the UxHw API (e.g., `UxHwDoubleGaussDist`) and uses the GNU Scientific Library (GSL)
random number generators to achieve that. This allows building our C/C++ demo applications
natively (i.e., on conventional architectures) and running native Monte Carlo evaluations
of our C/C++ demo applications without modifying the source code.
These source files are symlinks to the original files and are contained in the repository
[Signaloid-Demo-UxHwCompatibilityForNativeExecution](https://github.com/signaloid/Signaloid-Demo-UxHwCompatibilityForNativeExecution)
which is included as a submodule in `submodules/compat`.

## config.mk
Signaloid cores use this file to identify the source codes they will use when
building the C/C++ demo application.

# To Build Natively on Non-Signaloid Platforms
From the repository root, build with:
```
make local-build
```
This produces the native Monte Carlo executable `demo-native-mc` at the repository
root. See the `Prerequisites` section of the top-level `README.md` for how to install
the build dependencies.

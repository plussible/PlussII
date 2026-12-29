# Benchmarks

Every measured report of PlussII is here, accuracy and speed together, one folder for each space. A report says what was compared, on which data, with which commands, and what came out, so that you can check the API against the libraries you already know.

How to read them:

- A table that says whether two libraries **agree** is titled `Accuracy:`. A table that says how long a call **takes** is titled `Performance:`.
- Times are dated results from one machine. Each report names the machine, the build and the settings, and lists the commands that produced it.
- The programs, scripts and raw output behind a report stay in that space's `benchmarks/` directory. Each report links to them, and each folder's `README.md` says how to run them again.
- A report whose numbers no longer match a fresh run is a defect. Open an issue, or run the commands and send the new output.

## PlussQit: Series, Timeline and Duration

[Folder index](PlussQit/README.md)

| Report | What it compares |
|---|---|
| [Series against torch and numpy](PlussQit/SERIES_BENCHMARKING.md) | Elementwise, reduction, cumulative, sort, matrix product and Fourier-transform workloads |
| [Series against MATLAB](PlussQit/SERIES_MATLAB_BENCHMARKING.md) | The same operations timed in MATLAB |
| [Series correctness against torch](PlussQit/SERIES_CORRECTNESS.md) | Values, shapes and types of every Series operation, on the CPU |
| [Series gradient tape](PlussQit/SERIES_TAPE_BENCHMARKING.md) | Cost of a recorded operation, and taped work from several threads |
| [Timeline and Duration against numpy and pandas](PlussQit/TIMELINE_DURATION_CORRECTNESS.md) | Differential check of dates, times and durations |
| [Time zones in Timeline](PlussQit/TIMEZONE_DATABASE.md) | The IANA time-zone database against the reference, zone by zone |

## PlussMic: Shelf and DataFrame

[Folder index](PlussMic/README.md)

| Report | What it compares |
|---|---|
| [PlussMic and pandas: accuracy and speed](PlussMic/PANDAS_PARITY_BENCHMARKING.md) | Every comparable `Shelf` and `DataFrame` call against its pandas equivalent |
| [Method coverage of the pandas comparison](PlussMic/PANDAS_PARITY_COVERAGE.md) | Which method is compared with which call, and which have no counterpart |
| [DataFrame benchmark results](PlussMic/DATAFRAME_BENCHMARKING.md) | Alignment and other table workloads against pandas |
| [Slot storage](PlussMic/SLOT_STORAGE_BENCHMARKING.md) | The cost of the storage layouts behind a slot |

## PlussMa: optimization, solvers and natural science

[Folder index](PlussMa/README.md)

| Report | What it compares |
|---|---|
| [Optimization solvers against scipy.optimize](PlussMa/OPTIM_SCIPY_BENCHMARKING.md) | `linprog`, `milp`, `qp`, `roots`, `septima` and `optima` on shared problems |
| [Optimization solvers against MATLAB](PlussMa/OPTIM_MATLAB_BENCHMARKING.md) | The same problems, data and tolerances solved in MATLAB |
| [Optima against MATLAB fmincon](PlussMa/OPTIMA_VS_FMINCON_BENCHMARKING.md) | The four `optima` algorithms against `interior-point` and `sqp` |
| [NGARCH fits on a real returns file](PlussMa/NGARCH_OPTIMA_VS_FMINCON_BENCHMARKING.md) | Three conditional-variance models fitted by Optima and by fmincon |
| [Septima against Minimax and MATLAB](PlussMa/SEPTIMA_BENCHMARKING.md) | Many-parameter problems with bounds and constraints |
| [DFO against the MATLAB global and derivative-free solvers](PlussMa/DFO_VS_GLOBAL_BENCHMARKING.md) | Nelder-Mead, pattern search, differential evolution and particle swarm |
| [`optim::scan`: parallel against serial](PlussMa/OPTIM_SCAN_BENCHMARKING.md) | What running the starts in parallel gains, and whether the answers agree |
| [Optimizer benchmarking and findings](PlussMa/OPTIMIZER_BENCHMARKING.md) | A from-scratch implementation of a published optimizer, with its findings |
| [Optima clone-parity benchmarks](PlussMa/OPTIMA_CLONE_PARITY_BENCHMARKING.md) | A standing GARCH(1,1) slice of reproducible solver evidence |
| [Optima structured clone-parity benchmarks](PlussMa/OPTIMA_STRUCTURED_CLONE_PARITY_BENCHMARKING.md) | A larger structured family of the same evidence |
| [Optima pathology clone-parity benchmarks](PlussMa/OPTIMA_PATHOLOGY_CLONE_PARITY_BENCHMARKING.md) | Live runs that trigger pathological exits, to check the stall diagnostics |
| [Physics against numpy and scipy](PlussMa/NATSCI_PHYSICS_BENCHMARKING.md) | Thermodynamics, orbital elements, Kepler, propagation and Lambert routines |
| [Mechanics and quantum against numpy and scipy](PlussMa/NATSCI_MECHANICS_QUANTUM_BENCHMARKING.md) | N-body, leapfrog, Hamiltonian flow, Schrodinger and Lindblad evolution, spectrum, entropy and fidelity |
| [Fluids and spectral solvers](PlussMa/NATSCI_FLUIDS_BENCHMARKING.md) | Spectral transform and Poisson solve, Taylor-Green vortex, Sod shock tube, reacting step |
| [Biology against numpy and scipy](PlussMa/NATSCI_BIOLOGY_BENCHMARKING.md) | Growth laws, delayed-growth roots, enzyme progress-curve fits, flux balance |
| [Chemistry against numpy and scipy](PlussMa/NATSCI_CHEMISTRY_BENCHMARKING.md) | JMAK and Avrami, Eyring, Flory-Huggins binodals, Langmuir and BET isotherms |
| [Classification and regression reports against scikit-learn, SciPy and statsmodels](PlussMa/REGRESSION_REPORT_PARITY.md) | Accuracy of `classification::report`, `ols_report` and `glm_report` on 1192 values |
| [Stats distributions against R](PlussMa/STATS_DISTRIBUTIONS_PARITY.md) | `pdf`, `logpdf`, `cdf`, `logcdf` and `icdf` of 26 families against R's `d`, `p` and `q` functions (or a closed formula), tails included |
| [Stats hypothesis tests against R](PlussMa/STATS_TESTS_PARITY.md) | The t, variance, rank, Kolmogorov-Smirnov, ANOVA, chi-square, binomial, Fisher, symmetry, normality and kappa tests against R, with the Jarque-Bera p-value against a simulated null |
| [Stats regression against R](PlussMa/STATS_REGRESSION_PARITY.md) | `ols_fit`, `ols_report`, `glm_fit` and `glm_report` against `lm` and `glm`: coefficients, errors, robust covariances, fit statistics and influence diagnostics |
| [Stats time series against R](PlussMa/STATS_TIMESERIES_PARITY.md) | Autocorrelation, Ljung-Box, ARCH, ADF, KPSS, decomposition, ARIMA and seasonal ARIMA fits and forecasts against R |
| [Stats maximum-likelihood fits against R](PlussMa/STATS_ESTIMATION_PARITY.md) | `Distribution::MLE` for eleven families against `MASS::fitdistr` and closed forms: estimates, log-likelihood, standard errors |
| [Actuarial tools against closed forms in R](PlussMa/ACTUARIAL_PARITY.md) | Mortality laws, life tables, present values, commutation columns, valuation, loss models, layers, limited expected values, ratemaking and reserving against textbook definitions in R |

## PlussAI: machine learning

[Folder index](PlussAI/README.md)

| Report | What it compares |
|---|---|
| [classic against scikit-learn](PlussAI/CLASSIC_VS_SKLEARN.md) | Quality and speed of the models and preprocessing both libraries have |
| [lymph accuracy audit](PlussAI/LYMPH_REPORT.md) | Whether the DataFrame interface gives the numbers of the engine underneath |
| [NodeK against torch and TensorFlow](PlussAI/NODEK_PARITY.md) | Outputs, gradients and parameter trajectories of modules, losses and optimizers, then their speed |
| [Ice against NodeK and torchvision](PlussAI/ICE_PARITY.md) | Whether training through Ice ends with the same weights, and whether its image models compute what torchvision's do |
| [data-parallel training](PlussAI/NN_DATA_PARALLEL.md) | Whether a step on several replicas ends with the parameters of one-device training, and its step times |
| [data-parallel training on several GPUs](PlussAI/NN_MULTI_GPU_BENCHMARKING.md) | Whether a step on two GPUs ends with the parameters of the one-GPU step (V100, L40S, A100), its step times against PyTorch on the same node, where the time goes, and what is not done |
| [classic models against scikit-learn](PlussAI/CLASSIC_SKLEARN_BENCHMARKING.md) | Fit time, predict time and a quality score |
| [classic models against MATLAB](PlussAI/CLASSIC_MATLAB_BENCHMARKING.md) | The same models and data fitted in MATLAB |
| [What lymph costs over classic](PlussAI/LYMPH_OVERHEAD_BENCHMARKING.md) | The overhead of the DataFrame layer over the models it calls |
| [NodeK and Ice speed against torch and TensorFlow](PlussAI/SPEED_BENCHMARKS.md) | Layers, losses, optimizers and an Ice training call |

## Adding a report

Put a new report, accuracy or speed, in the folder of its space (a `*_BENCHMARKING.md`, or a `*_PARITY.md` or `*_REPORT.md` for a whole-library comparison), keep its runner and raw output in that space's `benchmarks/` directory, link to both from the report, and add a row to the table above in the same commit.

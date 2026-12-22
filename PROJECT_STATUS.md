# Project status

This page says what has been checked and what has not. It is meant to help you
judge where PlussII is solid today and where it is still rough.

PlussII is young. The public API is still settling, so names can change
between releases. Changes to shared names are listed in
[`docs/releases/transient.md`](docs/releases/transient.md) under
"Names that changed".

| Area | State |
| --- | --- |
| macOS, Linux, Windows builds | Built and checked on all three, Linux and Windows through GitHub Actions. Other distributions and compilers may differ. |
| CPU `pluss::Series` | Broad coverage with automated audits that compare operations and gradients against an independent reference. See `PlussQit/tools/audit/`. |
| Apple GPU (MPS) | Training of the neural-network models has been run end to end on Apple Silicon. Double precision (Float64) is not available on this backend. Small sequential computations are often faster on the CPU. |
| NVIDIA GPU (CUDA) | Series operations, neural-network layers, the audio library and the classic machine-learning models, Lymph, the vision operations and the text models (embeddings, text classification, tagging, entity recognition) have run on real NVIDIA GPUs (V100, L40, H100, RTX 6000) of one cluster, with nothing sent back to the CPU. Ice trains strict there too, and complex linear algebra (cuSOLVER and cuBLAS) runs on the card, and other cards, drivers and Windows are untried. See [`LIMITATIONS.md`](LIMITATIONS.md). |
| Performance | Some operations are faster than the reference library and some are slower. Speed parity is not claimed. Measured on one machine (2026-12-15): Series is ahead of torch on large elementwise arithmetic, reductions, matrix product and Fourier transforms, and behind on `where`, `sin`, `relu`, sorting and axis reductions; the classic models are ahead of scikit-learn on linear models and trees and behind on neighbour prediction, k-means, boosting quality and several preprocessing steps; the optimization solvers reach the same objectives as scipy and MATLAB on linear, integer, box-quadratic and GARCH problems but are slower on integer programs, simplex and GARCH, and at default tolerances their quadratic-program answers are accurate to about four digits (more with tighter tolerances); `optima` against `fmincon` reaches the same objective on Hock-Schittkowski, 120 random quadratic programs and GARCH, with fewer function evaluations, and on a particle-filter likelihood the default algorithm reaches a lower objective than `fmincon` sqp; Septima converges on bounded and constrained least squares to the objective of `fmincon` and recovers from steps into regions where the objective is undefined; the derivative-free solvers are ahead of or level with MATLAB's `fminsearch`, `patternsearch`, `ga` and `particleswarm` on most of six bounded test functions at equal budget, and behind on a few (listed in the report). Against MATLAB R2025b, Series is faster on most elementwise and reduction work and slower on sorting; the classic models fit faster than MATLAB's except boosting, k-means and nearest-neighbour prediction, and the boosting scores are lower. Details and commands: [Series](PlussQit/benchmarks/SERIES_BENCHMARKING.md) ([MATLAB](PlussQit/benchmarks/SERIES_MATLAB_BENCHMARKING.md)), [classic](PlussAI/benchmarks/CLASSIC_SKLEARN_BENCHMARKING.md) ([MATLAB](PlussAI/benchmarks/CLASSIC_MATLAB_BENCHMARKING.md)), [optimization](PlussMa/benchmarks/OPTIM_SCIPY_BENCHMARKING.md) ([MATLAB](PlussMa/benchmarks/OPTIM_MATLAB_BENCHMARKING.md), [fmincon](PlussMa/benchmarks/OPTIMA_VS_FMINCON_BENCHMARKING.md), [Septima](PlussMa/benchmarks/SEPTIMA_BENCHMARKING.md), [DFO](PlussMa/benchmarks/DFO_VS_GLOBAL_BENCHMARKING.md)). |
| Numerical modules | Each module's reference pages state its methods and options. Coverage and independent checking vary by module, so treat results in a field you rely on as something to verify. |
| Documentation | Guides and the API reference are published at [plussible.org/docs](https://plussible.org/docs). Some modules have fuller coverage than others. |

## Reporting what you find

If something here is out of date, or you find a result that looks wrong, please
open an issue. A correction to this page is as welcome as a fix to the code.

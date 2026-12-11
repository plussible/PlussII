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
| NVIDIA GPU (CUDA) | Kernels and tests exist. They have **not** yet been run on real NVIDIA hardware, so nothing here should be treated as verified. This work is in progress. |
| Performance | Some operations are faster than the reference library and some are slower. Speed parity is not claimed. Measured results are in [`docs/development/benchmarks.md`](docs/development/benchmarks.md). |
| Numerical modules | Each module's reference pages state its methods and options. Coverage and independent checking vary by module, so treat results in a field you rely on as something to verify. |
| Documentation | Guides and the API reference are published at [plussible.org/docs](https://plussible.org/docs). Some modules have fuller coverage than others. |

## Reporting what you find

If something here is out of date, or you find a result that looks wrong, please
open an issue. A correction to this page is as welcome as a fix to the code.

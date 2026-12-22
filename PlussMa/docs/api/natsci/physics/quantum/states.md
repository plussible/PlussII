# Quantum states and operators

States and operators of quantum systems: building kets, operators and sparse operators; norms, inner products and probabilities; observables and their expectation values; spectra and ground states; purity, entropy and fidelity; and the product and partial trace of composite systems.

```cpp
#include <pluss/ma.h>

namespace quantum = pluss::subsp::natsci::physics::quantum;
```

## Choosing a function

| Task | Function |
|---|---|
| A state from amplitudes | [`quantum::ket`](states/ket.md) |
| An operator from a matrix | [`quantum::op`](states/op.md) |
| A large operator from its entries | [`quantum::sparse_op`](states/sparse_op.md) |
| Length of a state | [`quantum::norm`](states/norm.md) |
| Scale to unit length | [`quantum::normalize`](states/normalize.md) |
| Overlap of two states | [`quantum::inner`](states/inner.md) |
| Probability of each outcome | [`quantum::prob`](states/prob.md) |
| Conjugate transpose | [`quantum::dag`](states/dag.md) |
| Trace | [`quantum::trace`](states/trace.md) |
| Test for a Hermitian operator | [`quantum::is_herm`](states/is_herm.md) |
| Density matrix | [`quantum::density`](states/density.md) |
| Expectation value | [`quantum::expect`](states/expect.md) |
| Apply an operator or channel | [`quantum::apply`](states/apply.md) |
| Purity | [`quantum::purity`](states/purity.md) |
| Eigenvalues and eigenvectors | [`quantum::spectrum`](states/spectrum.md) |
| Ground state | [`quantum::ground`](states/ground.md) |
| Entropy | [`quantum::entropy`](states/entropy.md) |
| Fidelity | [`quantum::fidelity`](states/fidelity.md) |
| Root fidelity | [`quantum::root_fidelity`](states/root_fidelity.md) |
| Product of systems | [`quantum::tensor`](states/tensor.md) |
| State of a subsystem | [`quantum::partial_trace`](states/partial_trace.md) |

## Pages

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

states/ket
states/op
states/sparse_op
states/norm
states/normalize
states/inner
states/prob
states/dag
states/trace
states/is_herm
states/density
states/expect
states/apply
states/purity
states/spectrum
states/ground
states/entropy
states/fidelity
states/root_fidelity
states/tensor
states/partial_trace
```
<!-- apiref:toctree:end -->

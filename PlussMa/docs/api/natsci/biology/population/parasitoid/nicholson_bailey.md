# `par::nicholson_bailey`

[Back to Host-parasitoid models](../parasitoid.md)

One generation of the Nicholson-Bailey host-parasitoid model.

## Signature

```cpp
pluss::Series par::nicholson_bailey(
    const pluss::Series& state,
    const Coeff& lambda,
    const Coeff& a,
    const Coeff& c);
```

## What It Does

Hosts reproduce at rate `lambda` and are attacked at random by parasitoids at search rate `a`; the fraction escaping is `exp(-a P)`. Each host that is parasitised yields `c` parasitoids:

```{math}
H' = \lambda H e^{-aP}, \qquad P' = c H \left(1 - e^{-aP}\right).
```

The interior equilibrium of this model is always unstable (oscillations that grow), which is the classic reason to add density dependence ([`par::beddington`](beddington.md)) or aggregation ([`par::negative_binomial`](negative_binomial.md)). Call it once for a step or repeatedly to run a trajectory.

## Parameters

`state`
: Hosts and parasitoids `[..., 2]`, the last axis `(H, P)`; leading axes are lanes.

`lambda`
: Host growth per generation in the absence of parasitoids. A number or a lane `Series`. Raising it raises the equilibrium parasitoid density.

`a`
: Search rate (area of discovery). Raising it lowers the host equilibrium.

`c`
: Parasitoids produced per parasitised host.

## Returns

A `Series` shaped like `state`: `(H', P')`.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when the last axis of `state` is not of size 2.

## Practical Examples

### Example 1

One step from `H = 100, P = 10` with `lambda = 2, a = 0.05, c = 1`.

<!-- example: natsci/reference/parasitoid/nicholson_bailey_1.cpp -->
<!-- /example -->

### Example 2

Growing oscillations: twelve generations from near the equilibrium. The deviation from the fixed point grows every cycle.

<!-- example: natsci/reference/parasitoid/nicholson_bailey_2.cpp -->
<!-- /example -->

### Example 3

Lanes: three search rates at once. Raising `a` lowers the host density after one step.

<!-- example: natsci/reference/parasitoid/nicholson_bailey_3.cpp -->
<!-- /example -->

### Example 4

A state that is not a (host, parasitoid) pair is rejected.

<!-- example: natsci/reference/parasitoid/nicholson_bailey_4.cpp -->
<!-- /example -->

## See Also

- [`par::nicholson_bailey_equilibrium`](nicholson_bailey_equilibrium.md) is the fixed point.
- [`par::jacobian`](jacobian.md) and [`par::spectral_radius`](spectral_radius.md) test its stability.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="next-link" href="beddington.html">
    <span class="label">Next</span>
    <span class="title">beddington</span>
  </a>
</div>
<!-- apiref:nav:end -->

# `par::negative_binomial`

[Back to Host-parasitoid models](../parasitoid.md)

One generation of a host-parasitoid model with aggregated parasitoid attacks.

## Signature

```cpp
pluss::Series par::negative_binomial(
    const pluss::Series& state,
    const Coeff& lambda,
    const Coeff& a,
    const Coeff& c,
    const Coeff& k);
```

## What It Does

Parasitoids that cluster on some hosts leave others unattacked, so a negative binomial replaces the random-search escape fraction. With clumping parameter `k`:

```{math}
H' = \lambda H \left(1 + \frac{aP}{k}\right)^{-k}, \qquad P' = c H \left(1 - \left(1 + \frac{aP}{k}\right)^{-k}\right).
```

As `k` grows the escape fraction tends to `exp(-aP)` and the model becomes [`par::nicholson_bailey`](nicholson_bailey.md). Small `k` means strong aggregation, which stabilises the equilibrium.

## Parameters

`state`
: Hosts and parasitoids `[..., 2]`.

`lambda`
: Host growth per generation.

`a`
: Search rate.

`c`
: Parasitoids per parasitised host.

`k`
: Clumping parameter, positive. Small values mean strong aggregation.

## Returns

A `Series` shaped like `state`.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when the last axis of `state` is not of size 2.

## Practical Examples

### Example 1

One step, against the formula.

<!-- example: natsci/reference/parasitoid/negative_binomial_1.cpp -->
<!-- /example -->

### Example 2

The limit of large `k`: the step approaches the Nicholson-Bailey step.

<!-- example: natsci/reference/parasitoid/negative_binomial_2.cpp -->
<!-- /example -->

### Example 3

Stability against aggregation: a population started 0.1% from the equilibrium returns to it for a clumped model (`k = 0.5`) and moves away from it for an almost random one (`k = 50`). Relative distance from the equilibrium after 40 generations.

<!-- example: natsci/reference/parasitoid/negative_binomial_3.cpp -->
<!-- /example -->

## See Also

- [`par::negative_binomial_equilibrium`](negative_binomial_equilibrium.md) is the fixed point.
- [`par::nicholson_bailey`](nicholson_bailey.md) is the limit of large `k`.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="beddington.html">
    <span class="label">Previous</span>
    <span class="title">beddington</span>
  </a>
  <a class="next-link" href="nicholson_bailey_equilibrium.html">
    <span class="label">Next</span>
    <span class="title">nicholson_bailey_equilibrium</span>
  </a>
</div>
<!-- apiref:nav:end -->

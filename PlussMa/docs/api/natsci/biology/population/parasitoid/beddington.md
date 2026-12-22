# `par::beddington`

[Back to Host-parasitoid models](../parasitoid.md)

One generation of a host-parasitoid model with density-dependent host growth.

## Signature

```cpp
pluss::Series par::beddington(
    const pluss::Series& state,
    const Coeff& r,
    const Coeff& k,
    const Coeff& a,
    const Coeff& c);
```

## What It Does

Replaces the density-independent growth of [`par::nicholson_bailey`](nicholson_bailey.md) by a Ricker form, so hosts limit themselves when parasitoids are absent:

```{math}
H' = H \exp\left(r\left(1 - \frac{H}{K}\right) - aP\right), \qquad P' = c H \left(1 - e^{-aP}\right).
```

Whether parasitoids persist, settle or cycle depends on `r`, `a` and `c`; for large `r` the host map itself oscillates.

## Parameters

`state`
: Hosts and parasitoids `[..., 2]`.

`r`
: Intrinsic host growth rate. Raising it destabilises.

`k`
: Host carrying capacity without parasitoids.

`a`
: Search rate.

`c`
: Parasitoids per parasitised host.

## Returns

A `Series` shaped like `state`.

## Errors

Raises `pluss::Error` (message beginning `natsci:`) when the last axis of `state` is not of size 2.

## Practical Examples

### Example 1

With no parasitoids the hosts follow the Ricker map: one step from `H = 50` with `r = 1, K = 100`.

<!-- example: natsci/reference/parasitoid/beddington_1.cpp -->
<!-- /example -->

### Example 2

Outcomes depend on the parameters: with `r = 0.6, K = 100, a = 0.02` the parasitoids persist for `c = 2` and are lost for `c = 5`. Densities after 2000 and 2001 generations.

<!-- example: natsci/reference/parasitoid/beddington_2.cpp -->
<!-- /example -->

### Example 3

Three growth rates at once, one generation each from the same state.

<!-- example: natsci/reference/parasitoid/beddington_3.cpp -->
<!-- /example -->

## See Also

- [`par::nicholson_bailey`](nicholson_bailey.md) is the model without density dependence.
- [`par::spectral_radius`](spectral_radius.md) tests stability.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nicholson_bailey.html">
    <span class="label">Previous</span>
    <span class="title">nicholson_bailey</span>
  </a>
  <a class="next-link" href="negative_binomial.html">
    <span class="label">Next</span>
    <span class="title">negative_binomial</span>
  </a>
</div>
<!-- apiref:nav:end -->

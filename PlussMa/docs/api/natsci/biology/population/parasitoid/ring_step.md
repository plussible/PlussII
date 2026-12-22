# `par::ring_step`

[Back to Host-parasitoid models](../parasitoid.md)

One generation of a ring of coupled patches: local growth, then diffusive dispersal.

## Signature

```cpp
pluss::Series par::ring_step(
    const std::function<pluss::Series(const pluss::Series&)>& local,
    const pluss::Series& n,
    double dispersal);
```

## What It Does

Applies the local growth map `f` to every patch and then moves a fraction `dispersal` of each patch's population equally to its two neighbours on a ring: `n_i' = (1 - d) f(n_i) + d/2 (f(n_{i-1}) + f(n_{i+1}))`. Total population after growth is conserved by dispersal. Coupled-map lattices like this show synchrony, travelling patterns and spatial chaos; [`par::synchrony`](synchrony.md) measures how alike the patches are.

## Parameters

`local`
: The local growth map applied elementwise to the patch densities.

`n`
: Densities `[..., m]`, with the last axis the `m` patches around the ring.

`dispersal`
: Fraction `d` in `[0, 1]` that leaves each patch. 0 decouples the patches; 1 gives each patch the average of its neighbours.

## Returns

A `Series` shaped like `n`.

## Errors

None are raised.

## Practical Examples

### Example 1

With the identity as the local map the ring only diffuses: the total is conserved and a cosine pattern shrinks by the factor `1 - d + d cos(2 pi / m)` per step.

<!-- example: natsci/reference/parasitoid/ring_step_1.cpp -->
<!-- /example -->

### Example 2

A step with logistic growth `3.9 x (1 - x)`: a single raised patch spreads to its neighbours.

<!-- example: natsci/reference/parasitoid/ring_step_2.cpp -->
<!-- /example -->

### Example 3

Lanes: the same ring with three dispersal rates, applying ring steps to a batch `[3, 9]` one dispersal at a time.

<!-- example: natsci/reference/parasitoid/ring_step_3.cpp -->
<!-- /example -->

## See Also

- [`par::synchrony`](synchrony.md) measures the spatial spread.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="spectral_radius.html">
    <span class="label">Previous</span>
    <span class="title">spectral_radius</span>
  </a>
  <a class="next-link" href="synchrony.html">
    <span class="label">Next</span>
    <span class="title">synchrony</span>
  </a>
</div>
<!-- apiref:nav:end -->

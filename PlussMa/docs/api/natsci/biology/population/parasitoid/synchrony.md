# `par::synchrony`

[Back to Host-parasitoid models](../parasitoid.md)

The spatial standard deviation of patch densities: zero when all patches agree.

## Signature

```cpp
pluss::Series par::synchrony(
    const pluss::Series& n);
```

## What It Does

The population standard deviation across the patches of a ring, `sqrt(mean((n_i - mean(n))^2))`, over the last axis. It is 0 when every patch has the same density and grows as patches drift apart, so it measures how synchronised a coupled-map lattice is.

## Parameters

`n`
: Patch densities `[..., m]`.

## Returns

A `Series` `[...]`: the spread of each lattice.

## Errors

None are raised.

## Practical Examples

### Example 1

Identical patches have spread 0; patches 0 and 2 have mean 1 and spread 1.

<!-- example: natsci/reference/parasitoid/synchrony_1.cpp -->
<!-- /example -->

### Example 2

Dispersal removes spatial pattern: with no local growth, an alternating pattern `0.5 +/- 0.3` on 30 patches loses a factor `|1 - 2d|` of its spread each generation, so after 5 generations the spread is `0.3 |1 - 2d|^5`.

<!-- example: natsci/reference/parasitoid/synchrony_2.cpp -->
<!-- /example -->

### Example 3

Lanes: two lattices at once, one synchronised and one not.

<!-- example: natsci/reference/parasitoid/synchrony_3.cpp -->
<!-- /example -->

## See Also

- [`par::ring_step`](ring_step.md) advances the lattice.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ring_step.html">
    <span class="label">Previous</span>
    <span class="title">ring_step</span>
  </a>
</div>
<!-- apiref:nav:end -->

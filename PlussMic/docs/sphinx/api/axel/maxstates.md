# Axel::maxstates

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
std::int64_t Axel::maxstates()
```

## What It Does

Uses the public contract shown above to inspect, transform, summarize, or combine the current object without changing the rest of its alignment model unexpectedly.

## Parameters

`None`

## Returns

`std::int64_t`
    Integer count, size, or positional result.

## Examples

Example 1. Call the simplest overload.

```cpp
auto r0 = pluss::scribble::Registry({
    {"ids", pluss::scribble::Slot({pluss::make_series(1), pluss::make_series(2)})},
});
auto r1 = pluss::scribble::Registry({
    {"ids", pluss::scribble::Slot({pluss::make_series(3), pluss::make_series(4)})},
});
auto axel = pluss::scribble::Axel({r0, r1});

auto out = axel.maxstates();
```

### Output

```text
The call completes and returns the contract described under Output.
```


<div class="pluss-inline-prev-next">
  <a class="prev-link" href="maxfields.html">
    <span class="label">Previous</span>
    <span class="title">maxfields</span>
  </a>
  <a class="next-link" href="mean_depth.html">
    <span class="label">Next</span>
    <span class="title">mean_depth</span>
  </a>
</div>

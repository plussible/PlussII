# Registry::ts

[Back to Registry API Reference](../../registry_api_reference)

## Signatures

```cpp
RegistryTimeSeriesAccessor Registry::ts()

RegistryTimeSeriesAccessor Registry::ts(const RegistryTsOptions& options)
```

## What It Does

This is part of the time-aware surface and expects timeline or time-index semantics.

## Parameters

**options**

Typed loader, renderer, SQL, plotting, or policy options for this overload.

## Returns

`RegistryTimeSeriesAccessor`
    Value produced by this call.

## Examples

Example 1. Call the simplest overload.

```cpp
auto rg = pluss::scribble::Registry({
    {"ids", pluss::scribble::Slot({pluss::make_series(1), pluss::make_series(2), pluss::make_series(3)})},
    {"city", pluss::scribble::Slot({pluss::make_note("Accra"), pluss::make_note("Tema"), pluss::make_note("Kumasi")})},
});

auto out = rg.ts();
```

### Output

```text
The call completes and returns the contract described under Output.
```
Example 2. Pass an explicit options object to control the operation.

```cpp
auto rg = pluss::scribble::Registry({
    {"ids", pluss::scribble::Slot({pluss::make_series(1), pluss::make_series(2), pluss::make_series(3)})},
    {"city", pluss::scribble::Slot({pluss::make_note("Accra"), pluss::make_note("Tema"), pluss::make_note("Kumasi")})},
});

auto out = rg.ts();
```

### Output

```text
The call completes and returns the contract described under Output.
```


<div class="pluss-inline-prev-next">
  <a class="prev-link" href="truediv.html">
    <span class="label">Previous</span>
    <span class="title">truediv</span>
  </a>
  <a class="next-link" href="unify.html">
    <span class="label">Next</span>
    <span class="title">unify</span>
  </a>
</div>

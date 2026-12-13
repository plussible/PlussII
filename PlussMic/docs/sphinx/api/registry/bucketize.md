# Registry::bucketize

[Back to Registry API Reference](../../registry_api_reference)

## Signatures

```cpp
Registry Registry::bucketize(pluss::RangeView<double> bins, pluss::RangeView<std::int64_t> labels = {}, bool right = true, bool include_lowest = true, const std::optional<Policy::Kinds>& kinds = std::nullopt)

Registry Registry::bucketize(pluss::RangeView<std::string_view> fields, pluss::RangeView<double> bins, pluss::RangeView<std::int64_t> labels = {}, bool right = true, bool include_lowest = true, const std::optional<Policy::Kinds>& kinds = std::nullopt)

Registry Registry::bucketize(std::string_view field, pluss::RangeView<double> bins, pluss::RangeView<std::int64_t> labels = {}, bool right = true, bool include_lowest = true, const std::optional<Policy::Kinds>& kinds = std::nullopt)
```

## What It Does

Uses the public contract shown above to inspect, transform, summarize, or combine the current object without changing the rest of its alignment model unexpectedly.

## Parameters

**bins**

Strictly increasing interval edges used to define bucket boundaries.

**labels**

Optional integer labels assigned to the output buckets. Leave empty to let PlussMic use `0, 1, 2, ...`.

**right**

When `true`, intervals are right-closed. When `false`, they are left-closed and right-open.

**include_lowest**

When `true`, the first bucket also includes its left edge.

**kinds**

Parameter used by this overload. The examples below show the supported call shapes and how the argument changes behavior.

**fields**

Feature or field names supplied as a lightweight view over several strings.

**field**

Name of the target stream in the catalog.

## Returns

`Registry`
    Value produced by this call.

## Examples

Example 1. Pass several integer positions together.

```cpp
auto rg = pluss::scribble::Registry({
    {"ids", pluss::scribble::Slot({pluss::make_series(1), pluss::make_series(2), pluss::make_series(3)})},
    {"city", pluss::scribble::Slot({pluss::make_note("Accra"), pluss::make_note("Tema"), pluss::make_note("Kumasi")})},
});

auto out = rg.bucketize();
```

### Output

```text
The call completes and returns the contract described under Output.
```
Example 2. Pass several integer positions together.

```cpp
auto rg = pluss::scribble::Registry({
    {"ids", pluss::scribble::Slot({pluss::make_series(1), pluss::make_series(2), pluss::make_series(3)})},
    {"city", pluss::scribble::Slot({pluss::make_note("Accra"), pluss::make_note("Tema"), pluss::make_note("Kumasi")})},
});

auto out = rg.bucketize();
```

### Output

```text
The call completes and returns the contract described under Output.
```
Example 3. Pass several integer positions together.

```cpp
auto rg = pluss::scribble::Registry({
    {"ids", pluss::scribble::Slot({pluss::make_series(1), pluss::make_series(2), pluss::make_series(3)})},
    {"city", pluss::scribble::Slot({pluss::make_note("Accra"), pluss::make_note("Tema"), pluss::make_note("Kumasi")})},
});

auto out = rg.bucketize();
```

### Output

```text
The call completes and returns the contract described under Output.
```


<div class="pluss-inline-prev-next">
  <a class="prev-link" href="bottom.html">
    <span class="label">Previous</span>
    <span class="title">bottom</span>
  </a>
  <a class="next-link" href="cache_stats.html">
    <span class="label">Next</span>
    <span class="title">cache_stats</span>
  </a>
</div>

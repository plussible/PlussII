# Catalog::bucketize

[Back to Catalog API Reference](../../catalog_api_reference)

## Signatures

```cpp
Catalog Catalog::bucketize(pluss::RangeView<double> bins, pluss::RangeView<std::int64_t> labels = {}, bool right = true, bool include_lowest = true)

Catalog Catalog::bucketize(pluss::RangeView<std::string_view> keys, pluss::RangeView<double> bins, pluss::RangeView<std::int64_t> labels = {}, bool right = true, bool include_lowest = true)

Catalog Catalog::bucketize(std::string_view key, pluss::RangeView<double> bins, pluss::RangeView<std::int64_t> labels = {}, bool right = true, bool include_lowest = true)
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

**keys**

Collection of slot or stream names to keep, drop, or rewrite together.

**key**

Name of the target slot or stream.

## Returns

`Catalog`
    Value produced by this call.

## Examples

Example 1. Pass several integer positions together.

```cpp
using namespace pluss::kindle::literals;
auto ct = pluss::kindle::Catalog({
    "id"_k = pluss::kindle::Stream(pluss::make_series({1, 2, 3})),
    "city"_k = pluss::kindle::Stream(pluss::make_note({"Accra", "Tema", "Kumasi"})),
});

auto out = ct.bucketize();
```

### Output

```text
The call completes and returns the contract described under Output.
```
Example 2. Pass several integer positions together.

```cpp
using namespace pluss::kindle::literals;
auto ct = pluss::kindle::Catalog({
    "id"_k = pluss::kindle::Stream(pluss::make_series({1, 2, 3})),
    "city"_k = pluss::kindle::Stream(pluss::make_note({"Accra", "Tema", "Kumasi"})),
});

auto out = ct.bucketize();
```

### Output

```text
The call completes and returns the contract described under Output.
```
Example 3. Pass several integer positions together.

```cpp
using namespace pluss::kindle::literals;
auto ct = pluss::kindle::Catalog({
    "id"_k = pluss::kindle::Stream(pluss::make_series({1, 2, 3})),
    "city"_k = pluss::kindle::Stream(pluss::make_note({"Accra", "Tema", "Kumasi"})),
});

auto out = ct.bucketize();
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

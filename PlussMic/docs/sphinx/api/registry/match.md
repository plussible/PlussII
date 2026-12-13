# Registry::match

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
FrameMatch Registry::match(const Registry& other, const pluss::table::FrameMatchOptions& options = {})
```

## What It Does

Uses the public contract shown above to inspect, transform, summarize, or combine the current object without changing the rest of its alignment model unexpectedly.

## Parameters

**other**

Second frame, shelf, or scalar operand supplied for binary combination, comparison, alignment, or join-style work.

**options**

Typed loader, renderer, SQL, plotting, or policy options for this overload.

## Returns

`FrameMatch`
    Pair containing matched `left` and `right` frames with identical case and feature axes.

## Examples

Example 1. Pass an explicit options object to control the operation.

```cpp
auto rg = pluss::scribble::Registry({
    {"ids", pluss::scribble::Slot({pluss::make_series(1), pluss::make_series(2), pluss::make_series(3)})},
    {"city", pluss::scribble::Slot({pluss::make_note("Accra"), pluss::make_note("Tema"), pluss::make_note("Kumasi")})},
});

auto out = rg.match();
```

### Output

```text
The call completes and returns the contract described under Output.
```


<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mask.html">
    <span class="label">Previous</span>
    <span class="title">mask</span>
  </a>
  <a class="next-link" href="match_keys.html">
    <span class="label">Next</span>
    <span class="title">match_keys</span>
  </a>
</div>

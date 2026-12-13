# Registry::join_detailed

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
JoinResult Registry::join_detailed(const Registry& other, const pluss::kindle::CatalogJoinSpec& spec, const pluss::kindle::CatalogJoinOptions& options = {})
```

## What It Does

Uses the public contract shown above to inspect, transform, summarize, or combine the current object without changing the rest of its alignment model unexpectedly.

## Parameters

**other**

Second frame, shelf, or scalar operand supplied for binary combination, comparison, alignment, or join-style work.

**spec**

Structured reorder description. It lets you move a subset of features to the front, back, or relative to one anchor feature without listing the entire schema.

**options**

Typed loader, renderer, SQL, plotting, or policy options for this overload.

## Returns

`JoinResult`
    Value produced by this call.

## Examples

Example 1. Pass an explicit options object to control the operation.

```cpp
auto rg = pluss::scribble::Registry({
    {"ids", pluss::scribble::Slot({pluss::make_series(1), pluss::make_series(2), pluss::make_series(3)})},
    {"city", pluss::scribble::Slot({pluss::make_note("Accra"), pluss::make_note("Tema"), pluss::make_note("Kumasi")})},
});

auto out = rg.join_detailed();
```

### Output

```text
The call completes and returns the contract described under Output.
```


<div class="pluss-inline-prev-next">
  <a class="prev-link" href="join.html">
    <span class="label">Previous</span>
    <span class="title">join</span>
  </a>
  <a class="next-link" href="keywords.html">
    <span class="label">Next</span>
    <span class="title">keywords</span>
  </a>
</div>

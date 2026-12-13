# Registry::join

[Back to Registry API Reference](../../registry_api_reference)

## Signatures

```cpp
Registry Registry::join(const Registry& other, const pluss::kindle::CatalogJoinSpec& spec, const pluss::kindle::CatalogJoinOptions& options = {})

Registry Registry::join(const Registry& other, std::string collision_suffix = "_right")
```

## What It Does

Use this when you need to merge compatible objects or extend the current one with another input.

## Parameters

**other**

Second frame, shelf, or scalar operand supplied for binary combination, comparison, alignment, or join-style work.

**spec**

Structured reorder description. It lets you move a subset of features to the front, back, or relative to one anchor feature without listing the entire schema.

**options**

Typed loader, renderer, SQL, plotting, or policy options for this overload.

**collision_suffix**

Suffix added when a second frame contributes a feature name that already exists on the left-hand side.

## Returns

`Registry`
    Value produced by this call.

## Examples

Example 1. Pass an explicit options object to control the operation.

```cpp
auto rg = pluss::scribble::Registry({
    {"ids", pluss::scribble::Slot({pluss::make_series(1), pluss::make_series(2), pluss::make_series(3)})},
    {"city", pluss::scribble::Slot({pluss::make_note("Accra"), pluss::make_note("Tema"), pluss::make_note("Kumasi")})},
});

auto out = rg.join();
```

### Output

```text
The call completes and returns the contract described under Output.
```
Example 2. Use the overload whose parameter combination matches the data you already have and the amount of control you want over the result.

```cpp
auto rg = pluss::scribble::Registry({
    {"ids", pluss::scribble::Slot({pluss::make_series(1), pluss::make_series(2), pluss::make_series(3)})},
    {"city", pluss::scribble::Slot({pluss::make_note("Accra"), pluss::make_note("Tema"), pluss::make_note("Kumasi")})},
});

auto out = rg.join();
```

### Output

```text
The call completes and returns the contract described under Output.
```


<div class="pluss-inline-prev-next">
  <a class="prev-link" href="isposinf.html">
    <span class="label">Previous</span>
    <span class="title">isposinf</span>
  </a>
  <a class="next-link" href="join_detailed.html">
    <span class="label">Next</span>
    <span class="title">join_detailed</span>
  </a>
</div>

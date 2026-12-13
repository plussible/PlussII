# Registry::keywords

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
Registry Registry::keywords(std::string_view field, int top_n = 10)
```

## What It Does

This is part of the text-processing surface for note-backed or text-oriented data.

## Parameters

**field**

Name of the target stream in the catalog.

**top_n**

Optional cap on how many grouped rows to keep after sorting. Use `0` to keep every group.

## Returns

`Registry`
    Value produced by this call.

## Examples

Example 1. Use the overload whose parameter combination matches the data you already have and the amount of control you want over the result.

```cpp
auto rg = pluss::scribble::Registry({
    {"ids", pluss::scribble::Slot({pluss::make_series(1), pluss::make_series(2), pluss::make_series(3)})},
    {"city", pluss::scribble::Slot({pluss::make_note("Accra"), pluss::make_note("Tema"), pluss::make_note("Kumasi")})},
});

auto out = rg.keywords();
```

### Output

```text
The call completes and returns the contract described under Output.
```


<div class="pluss-inline-prev-next">
  <a class="prev-link" href="join_detailed.html">
    <span class="label">Previous</span>
    <span class="title">join_detailed</span>
  </a>
  <a class="next-link" href="kindelize.html">
    <span class="label">Next</span>
    <span class="title">kindelize</span>
  </a>
</div>

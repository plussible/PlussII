# Registry::similarity

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
Registry Registry::similarity(std::string_view field1, std::string_view field2, std::string_view method = "cosine")
```

## What It Does

This is part of the text-processing surface for note-backed or text-oriented data.

## Parameters

**field1**

First named field used by this overload.

**field2**

Second named field used by this overload.

**method**

Method selector string understood by this overload.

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

auto out = rg.similarity();
```

### Output

```text
The call completes and returns the contract described under Output.
```


<div class="pluss-inline-prev-next">
  <a class="prev-link" href="shuffle.html">
    <span class="label">Previous</span>
    <span class="title">shuffle</span>
  </a>
  <a class="next-link" href="skew.html">
    <span class="label">Next</span>
    <span class="title">skew</span>
  </a>
</div>

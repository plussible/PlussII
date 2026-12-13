# Registry::select

[Back to Registry API Reference](../../registry_api_reference)

## Signatures

```cpp
Registry Registry::select(pluss::RangeView<pluss::table::Shelf> conditions, pluss::RangeView<Registry> choices, const Registry& default_value)

Registry Registry::select(std::initializer_list<pluss::table::Shelf> conditions, std::initializer_list<Registry> choices, const Registry& default_value)
```

## What It Does

Keeps only the named slots and preserves their shared positional alignment.

## Parameters

**conditions**

Ordered collection used by a select-style overload. Each condition or choice is matched positionally with the others.

**choices**

Ordered collection used by a select-style overload. Each condition or choice is matched positionally with the others.

**default_value**

Fallback value written anywhere the input is missing or unmatched.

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

auto out = rg.select({"ids"});
```

### Output

```text
rg.head():
ids  -> Slot([Series(1), Series(2), Series(3)])
city -> Slot([Note("Accra"), Note("Tema"), Note("Kumasi")])

out.head():
ids  -> Slot([Series(1), Series(2), Series(3)])
city -> Slot([Note("Accra"), Note("Tema"), Note("Kumasi")])
```
Example 2. Use the overload whose parameter combination matches the data you already have and the amount of control you want over the result.

```cpp
auto rg = pluss::scribble::Registry({
    {"ids", pluss::scribble::Slot({pluss::make_series(1), pluss::make_series(2), pluss::make_series(3)})},
    {"city", pluss::scribble::Slot({pluss::make_note("Accra"), pluss::make_note("Tema"), pluss::make_note("Kumasi")})},
});

auto out = rg.select({"ids"});
```

### Output

```text
rg.head():
ids  -> Slot([Series(1), Series(2), Series(3)])
city -> Slot([Note("Accra"), Note("Tema"), Note("Kumasi")])

out.head():
ids  -> Slot([Series(1), Series(2), Series(3)])
city -> Slot([Note("Accra"), Note("Tema"), Note("Kumasi")])
```


<div class="pluss-inline-prev-next">
  <a class="prev-link" href="search.html">
    <span class="label">Previous</span>
    <span class="title">search</span>
  </a>
  <a class="next-link" href="set.html">
    <span class="label">Next</span>
    <span class="title">set</span>
  </a>
</div>

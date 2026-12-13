# Registry::split

[Back to Registry API Reference](../../registry_api_reference)

## Signatures

```cpp
std::pair<Registry, Registry> Registry::split(double frac)

std::pair<Registry, Registry> Registry::split(double frac, Axis axis, bool shuffle = false)

std::pair<Registry, Registry> Registry::split(double frac, const pluss::table::DataFrame::SplitOptions& options)

std::pair<Registry, Registry> Registry::split(double frac, std::uint64_t random_state, Axis axis = Axis::State, bool shuffle = true)
```

## What It Does

Uses the public contract shown above to inspect, transform, summarize, or combine the current object without changing the rest of its alignment model unexpectedly.

## Parameters

**frac**

Parameter used by this overload. The examples below show the supported call shapes and how the argument changes behavior.

**axis**

Axis selector. On `DataFrame`, `0` usually means rows/cases and `1` means features/columns.

**shuffle**

Boolean switch that changes how this overload behaves. Read the method notes and examples to see the effect of `true` versus `false`.

**options**

Typed loader, renderer, SQL, plotting, or policy options for this overload.

**random_state**

Optional seed used to make sampling or shuffling reproducible.

## Returns

`std::pair<Registry, Registry>`
    Value produced by this call.

## Examples

Example 1. Use the overload whose parameter combination matches the data you already have and the amount of control you want over the result.

```cpp
auto rg = pluss::scribble::Registry({
    {"ids", pluss::scribble::Slot({pluss::make_series(1), pluss::make_series(2), pluss::make_series(3)})},
    {"city", pluss::scribble::Slot({pluss::make_note("Accra"), pluss::make_note("Tema"), pluss::make_note("Kumasi")})},
});

auto out = rg.split();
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

auto out = rg.split();
```

### Output

```text
The call completes and returns the contract described under Output.
```
Example 3. Pass an explicit options object to control the operation.

```cpp
auto rg = pluss::scribble::Registry({
    {"ids", pluss::scribble::Slot({pluss::make_series(1), pluss::make_series(2), pluss::make_series(3)})},
    {"city", pluss::scribble::Slot({pluss::make_note("Accra"), pluss::make_note("Tema"), pluss::make_note("Kumasi")})},
});

auto out = rg.split();
```

### Output

```text
The call completes and returns the contract described under Output.
```
Example 4. Use the overload whose parameter combination matches the data you already have and the amount of control you want over the result.

```cpp
auto rg = pluss::scribble::Registry({
    {"ids", pluss::scribble::Slot({pluss::make_series(1), pluss::make_series(2), pluss::make_series(3)})},
    {"city", pluss::scribble::Slot({pluss::make_note("Accra"), pluss::make_note("Tema"), pluss::make_note("Kumasi")})},
});

auto out = rg.split();
```

### Output

```text
The call completes and returns the contract described under Output.
```


<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sort.html">
    <span class="label">Previous</span>
    <span class="title">sort</span>
  </a>
  <a class="next-link" href="sql.html">
    <span class="label">Next</span>
    <span class="title">sql</span>
  </a>
</div>

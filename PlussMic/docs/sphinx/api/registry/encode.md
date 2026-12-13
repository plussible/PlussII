# Registry::encode

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
Registry Registry::encode(std::string_view field, pluss::table::EncodeMode mode = pluss::table::EncodeMode::OneHot, const pluss::table::EncodeOptions& options = {})
```

## What It Does

Uses the public contract shown above to inspect, transform, summarize, or combine the current object without changing the rest of its alignment model unexpectedly.

## Parameters

**field**

Name of the target stream in the catalog.

**mode**

Parameter used by this overload. The examples below show the supported call shapes and how the argument changes behavior.

**options**

Typed loader, renderer, SQL, plotting, or policy options for this overload.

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

auto out = rg.encode();
```

### Output

```text
The call completes and returns the contract described under Output.
```


<div class="pluss-inline-prev-next">
  <a class="prev-link" href="empty.html">
    <span class="label">Previous</span>
    <span class="title">empty</span>
  </a>
  <a class="next-link" href="end.html">
    <span class="label">Next</span>
    <span class="title">end</span>
  </a>
</div>

# Registry::save_streams

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
void Registry::save_streams(std::string_view directory, std::string_view store_kind = "parquet")
```

## What It Does

Writes the current object to disk using the corresponding PlussMic saver route.

## Parameters

**directory**

Parameter used by this overload. The examples below show the supported call shapes and how the argument changes behavior.

**store_kind**

Parameter used by this overload. The examples below show the supported call shapes and how the argument changes behavior.

## Returns

`void`
    Performs the side effect and returns no value.

## Examples

Example 1. Use the overload whose parameter combination matches the data you already have and the amount of control you want over the result.

```cpp
auto rg = pluss::scribble::Registry({
    {"ids", pluss::scribble::Slot({pluss::make_series(1), pluss::make_series(2), pluss::make_series(3)})},
    {"city", pluss::scribble::Slot({pluss::make_note("Accra"), pluss::make_note("Tema"), pluss::make_note("Kumasi")})},
});

auto out = rg.save_streams();
```

### Output

```text
saved: out.*
```


<div class="pluss-inline-prev-next">
  <a class="prev-link" href="save_parquet.html">
    <span class="label">Previous</span>
    <span class="title">save_parquet</span>
  </a>
  <a class="next-link" href="save_txt.html">
    <span class="label">Next</span>
    <span class="title">save_txt</span>
  </a>
</div>

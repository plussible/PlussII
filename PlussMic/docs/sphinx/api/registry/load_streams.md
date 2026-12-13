# Registry::load_streams

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
Registry Registry::load_streams(std::string_view directory)
```

## What It Does

Loads the object from disk using the corresponding PlussMic loader route.

## Parameters

**directory**

Parameter used by this overload. The examples below show the supported call shapes and how the argument changes behavior.

## Returns

`Registry`
    Value produced by this call.

## Examples

Example 1. Use the overload whose parameter combination matches the data you already have and the amount of control you want over the result.

```cpp
auto out = pluss::scribble::Registry::load_streams("path/to/data.csv");
```

### Output

```text
out.head():
ids  -> Slot([Series(1), Series(2), Series(3)])
city -> Slot([Note("Accra"), Note("Tema"), Note("Kumasi")])
```


<div class="pluss-inline-prev-next">
  <a class="prev-link" href="load_parquet.html">
    <span class="label">Previous</span>
    <span class="title">load_parquet</span>
  </a>
  <a class="next-link" href="load_txt.html">
    <span class="label">Next</span>
    <span class="title">load_txt</span>
  </a>
</div>

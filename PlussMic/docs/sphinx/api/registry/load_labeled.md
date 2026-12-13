# Registry::load_labeled

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
Registry Registry::load_labeled(std::string_view filepath, std::string_view label_field, const pluss::loader::ReadCsvOptions& options = {})
```

## What It Does

Loads the object from disk using the corresponding PlussMic loader route.

## Parameters

**filepath**

File location to read from or write to. Use a neutral project path such as `path/to/data.csv`.

**label_field**

Parameter used by this overload. The examples below show the supported call shapes and how the argument changes behavior.

**options**

Typed loader, renderer, SQL, plotting, or policy options for this overload.

## Returns

`Registry`
    Value produced by this call.

## Examples

Example 1. Pass a typed reader-options object to control file loading details.

```cpp
pluss::loader::ReadCsvOptions options;
auto out = pluss::scribble::Registry::load_csv("path/to/data.csv", options);
```

### Output

```text
out.head():
ids  -> Slot([Series(1), Series(2), Series(3)])
city -> Slot([Note("Accra"), Note("Tema"), Note("Kumasi")])
```


<div class="pluss-inline-prev-next">
  <a class="prev-link" href="load_json.html">
    <span class="label">Previous</span>
    <span class="title">load_json</span>
  </a>
  <a class="next-link" href="load_parquet.html">
    <span class="label">Next</span>
    <span class="title">load_parquet</span>
  </a>
</div>

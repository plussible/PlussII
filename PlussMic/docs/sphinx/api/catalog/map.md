<!-- pluss-hand-authored -->

# Catalog::map

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::map(const std::function<pluss::kindle::Stream(const pluss::kindle::Stream&)>& fn) const
```

## What It Does

Applies a function to every key and gives a new catalog of the results.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | A function from a `Stream` to a `Stream`, called once for each key. |

## Returns

A new `Catalog` with the same keys. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Double every key.

<!-- example: kindle/reference/catalog/map_1.cpp -->
<!-- /example -->

### Example 2

The function sees one whole key at a time, so it can use running values.

<!-- example: kindle/reference/catalog/map_2.cpp -->
<!-- /example -->

### Example 3

An error: the results must keep the length of the key.

<!-- example: kindle/reference/catalog/map_3.cpp -->
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/map_4.cpp -->
<!-- /example -->

## See Also

- [`map_`](map_.md): in place
- [`assign`](assign.md): add one computed key

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lxor.html">
    <span class="label">Previous</span>
    <span class="title">lxor</span>
  </a>
  <a class="next-link" href="map_.html">
    <span class="label">Next</span>
    <span class="title">map_</span>
  </a>
</div>

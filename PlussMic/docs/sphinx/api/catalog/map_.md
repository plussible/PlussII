<!-- pluss-hand-authored -->

# Catalog::map_

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog& pluss::kindle::Catalog::map_(const std::function<pluss::kindle::Stream(const pluss::kindle::Stream&)>& fn)
```

## What It Does

Applies a function to every key in place, like `map` but changing this catalog and returning it.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | A function from a `Stream` to a `Stream`, called once for each key. |

## Returns

A reference to this catalog.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Change the catalog in place.

<!-- example: kindle/reference/catalog/map__1.cpp -->
<!-- /example -->

### Example 2

The call returns the catalog, so it chains.

<!-- example: kindle/reference/catalog/map__2.cpp -->
<!-- /example -->

### Example 3

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/map__3.cpp -->
<!-- /example -->

## See Also

- [`map`](map.md): a new catalog instead

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="map.html">
    <span class="label">Previous</span>
    <span class="title">map</span>
  </a>
  <a class="next-link" href="mask.html">
    <span class="label">Next</span>
    <span class="title">mask</span>
  </a>
</div>

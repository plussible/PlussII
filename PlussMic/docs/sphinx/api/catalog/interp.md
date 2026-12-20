<!-- pluss-hand-authored -->

# Catalog::interp

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::interp(pluss::msharp::RangeView::Of<std::string_view> keys = {}, std::int64_t limit = -1) const
```

## What It Does

Fills missing numbers by drawing a straight line between the present values on each side of a gap.

## Parameters

| Parameter | Meaning |
|---|---|
| `keys` | The keys to fill; without them every key. |
| `limit` | The most missing values to fill in one gap; -1 (default) fills them all. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Fill missing values on a straight line between the present neighbours.

<!-- example: kindle/reference/catalog/interp_1.cpp -->
<!-- /example -->

### Example 2

`limit` fills at most that many in a row.

<!-- example: kindle/reference/catalog/interp_2.cpp -->
<!-- /example -->

### Example 3

Only some keys.

<!-- example: kindle/reference/catalog/interp_3.cpp -->
<!-- /example -->

### Example 4

A gap at the start or end has no neighbour on one side and stays missing.

<!-- example: kindle/reference/catalog/interp_4.cpp -->
<!-- /example -->

### Example 5

An error: a named key must exist.

<!-- example: kindle/reference/catalog/interp_5.cpp -->
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/interp_6.cpp -->
<!-- /example -->

## See Also

- [`ffill`](ffill.md): carry the last value forward
- [`fillnull`](fillnull.md): fill with one value

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="insert.html">
    <span class="label">Previous</span>
    <span class="title">insert</span>
  </a>
  <a class="next-link" href="invalid.html">
    <span class="label">Next</span>
    <span class="title">invalid</span>
  </a>
</div>

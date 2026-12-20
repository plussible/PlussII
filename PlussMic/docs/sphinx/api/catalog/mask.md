<!-- pluss-hand-authored -->

# Catalog::mask

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::mask(const pluss::kindle::Stream& bool_mask, pluss::msharp::RangeView::Of<std::string_view> keys = {}) const
```

## What It Does

Makes the entries missing where a flag is true; the others stay. The catalog keeps its shape.

## Parameters

| Parameter | Meaning |
|---|---|
| `bool_mask` | A Bool stream with one flag per entry; true blanks the entry. |
| `keys` | The keys to blank; without them every key. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Blank the entries where the flag is true.

<!-- example: kindle/reference/catalog/mask_1.cpp -->
<!-- /example -->

### Example 2

Only some keys.

<!-- example: kindle/reference/catalog/mask_2.cpp -->
<!-- /example -->

### Example 3

A flag that is all false changes nothing.

<!-- example: kindle/reference/catalog/mask_3.cpp -->
<!-- /example -->

### Example 4

An error: the flag needs one entry per row.

<!-- example: kindle/reference/catalog/mask_4.cpp -->
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/mask_5.cpp -->
<!-- /example -->

## See Also

- [`where`](where.md): keep only the flagged rows
- [`replace`](replace.md): replace values
- [`put`](put.md): write values where a flag is true

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="map_.html">
    <span class="label">Previous</span>
    <span class="title">map_</span>
  </a>
  <a class="next-link" href="match.html">
    <span class="label">Next</span>
    <span class="title">match</span>
  </a>
</div>

<!-- pluss-hand-authored -->

# Catalog::replace

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::replace(double from, double to, pluss::msharp::RangeView::Of<std::string_view> keys = {}) const
pluss::kindle::Catalog pluss::kindle::Catalog::replace(double from, pluss::null_t to, pluss::msharp::RangeView::Of<std::string_view> keys = {}) const
pluss::kindle::Catalog pluss::kindle::Catalog::replace(pluss::null_t from, double to, pluss::msharp::RangeView::Of<std::string_view> keys = {}) const
```

## What It Does

Replaces every value equal to one number with another, or with missing, or replaces missing with a number.

## Parameters

| Parameter | Meaning |
|---|---|
| `from` | The number to replace, or `pluss::series::null` to replace missing values. |
| `to` | The new number, or `pluss::series::null` to make the values missing. |
| `keys` | The keys to change; without them every key. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Replace one number with another.

<!-- example: kindle/reference/catalog/replace_1.cpp -->
<!-- /example -->

### Example 2

Replace a number with missing.

<!-- example: kindle/reference/catalog/replace_2.cpp -->
<!-- /example -->

### Example 3

Replace missing with a number.

<!-- example: kindle/reference/catalog/replace_3.cpp -->
<!-- /example -->

### Example 4

Only some keys.

<!-- example: kindle/reference/catalog/replace_4.cpp -->
<!-- /example -->

### Example 5

A number that is not there changes nothing.

<!-- example: kindle/reference/catalog/replace_5.cpp -->
<!-- /example -->

### Example 6

An error: a named key must exist.

<!-- example: kindle/reference/catalog/replace_6.cpp -->
<!-- /example -->

### Example 7

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/replace_7.cpp -->
<!-- /example -->

## See Also

- [`fillnull`](fillnull.md): fill missing values
- [`mask`](mask.md): blank by a flag

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="repeated.html">
    <span class="label">Previous</span>
    <span class="title">repeated</span>
  </a>
  <a class="next-link" href="reshuffle.html">
    <span class="label">Next</span>
    <span class="title">reshuffle</span>
  </a>
</div>

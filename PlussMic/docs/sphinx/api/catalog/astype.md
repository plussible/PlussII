<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8b862f0dccda -->

# Catalog::astype

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::astype(pluss::codem::ScalarType dtype) const
pluss::kindle::Catalog pluss::kindle::Catalog::astype(std::initializer_list<std::pair<std::string_view, pluss::codem::ScalarType>> key_dtypes) const
pluss::kindle::Catalog pluss::kindle::Catalog::astype(pluss::msharp::RangeView::Of<std::pair<std::string_view, pluss::codem::ScalarType>> key_dtypes) const
```

## What It Does

Converts the values of every key, or of chosen keys, to another number type.

## Parameters

| Parameter | Meaning |
|---|---|
| `dtype` | The type for every key. |
| `key_dtypes` | Key and type pairs, for chosen keys only. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Every key to another type.

<!-- example: kindle/reference/catalog/astype_1.cpp -->
<!-- /example -->

### Example 2

Chosen keys to chosen types.

<!-- example: kindle/reference/catalog/astype_2.cpp -->
<!-- /example -->

### Example 3

Values are converted, not just relabelled.

<!-- example: kindle/reference/catalog/astype_3.cpp -->
<!-- /example -->

### Example 4

An error: a named key must exist.

<!-- example: kindle/reference/catalog/astype_4.cpp -->
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/astype_5.cpp -->
<!-- /example -->

## See Also

- [`dtypes`](dtypes.md): read the types
- [`cast`](cast.md): more conversions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="assign.html">
    <span class="label">Previous</span>
    <span class="title">assign</span>
  </a>
  <a class="next-link" href="audit_keys.html">
    <span class="label">Next</span>
    <span class="title">audit_keys</span>
  </a>
</div>

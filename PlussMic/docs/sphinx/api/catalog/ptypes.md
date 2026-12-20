<!-- pluss-hand-authored -->

# Catalog::ptypes

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Catalog::ptypes() const
```

## What It Does

Gives the kind of each key (`Series`, `Note`, ...), as text, labelled by the key.

## Parameters

None.

## Returns

A `Stream` of text, one entry per key.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The kind of each key.

<!-- example: kindle/reference/catalog/ptypes_1.cpp -->
<!-- /example -->

### Example 2

Different kinds of key.

<!-- example: kindle/reference/catalog/ptypes_2.cpp -->
<!-- /example -->

### Example 3

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/ptypes_3.cpp -->
<!-- /example -->

## See Also

- [`dtypes`](dtypes.md): kind and element type

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="prod.html">
    <span class="label">Previous</span>
    <span class="title">prod</span>
  </a>
  <a class="next-link" href="put.html">
    <span class="label">Next</span>
    <span class="title">put</span>
  </a>
</div>

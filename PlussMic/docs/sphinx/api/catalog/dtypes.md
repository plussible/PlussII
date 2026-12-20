<!-- pluss-hand-authored -->

# Catalog::dtypes

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Catalog::dtypes() const
```

## What It Does

Gives the kind and element type of each key, as text, labelled by the key.

## Parameters

None.

## Returns

A `Stream` of text, one entry per key.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The element type of every key.

<!-- example: kindle/reference/catalog/dtypes_1.cpp -->
<!-- /example -->

### Example 2

Different kinds of key.

<!-- example: kindle/reference/catalog/dtypes_2.cpp -->
<!-- /example -->

### Example 3

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/dtypes_3.cpp -->
<!-- /example -->

## See Also

- [`ptypes`](ptypes.md): the kind only
- [`astype`](astype.md): change the types

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dropposinf.html">
    <span class="label">Previous</span>
    <span class="title">dropposinf</span>
  </a>
  <a class="next-link" href="duplicated.html">
    <span class="label">Next</span>
    <span class="title">duplicated</span>
  </a>
</div>

<!-- pluss-hand-authored -->

# Catalog::unsqueeze

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
Archive pluss::kindle::Catalog::unsqueeze() const
Archive pluss::kindle::Catalog::unsqueeze(const pluss::kindle::Stream& depth_labels) const
```

## What It Does

Wraps a catalog in an `Archive` of depth one. An archive is a stack of catalogs; this is how a catalog enters one.

## Parameters

| Parameter | Meaning |
|---|---|
| `depth_labels` | One label for the depth; without it the depth is numbered. |

## Returns

An `Archive` holding this catalog.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

A catalog becomes a one-depth archive.

<!-- example: kindle/reference/catalog/unsqueeze_1.cpp -->
<!-- /example -->

### Example 2

With a label for that depth.

<!-- example: kindle/reference/catalog/unsqueeze_2.cpp -->
<!-- /example -->

### Example 3

The catalog comes back with `squeeze`.

<!-- example: kindle/reference/catalog/unsqueeze_3.cpp -->
<!-- /example -->

### Example 4

An error: the depth label must be one value.

<!-- example: kindle/reference/catalog/unsqueeze_4.cpp -->
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/unsqueeze_5.cpp -->
<!-- /example -->

## See Also

- [`stack`](stack.md): put keys end to end

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="unique.html">
    <span class="label">Previous</span>
    <span class="title">unique</span>
  </a>
  <a class="next-link" href="unstack.html">
    <span class="label">Next</span>
    <span class="title">unstack</span>
  </a>
</div>

<!-- pluss-hand-authored -->

# Catalog::assign

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::assign(std::string_view key, const pluss::kindle::Stream& value) const
pluss::kindle::Catalog pluss::kindle::Catalog::assign(std::string_view key, const std::function<pluss::kindle::Stream(const pluss::kindle::Catalog&)>& expr) const
pluss::kindle::Catalog pluss::kindle::Catalog::assign(pluss::msharp::RangeView::Of<std::pair<std::string, pluss::kindle::Stream>> assignments) const
pluss::kindle::Catalog pluss::kindle::Catalog::assign(std::initializer_list<std::pair<std::string_view, pluss::kindle::Stream>> assignments) const
pluss::kindle::Catalog pluss::kindle::Catalog::assign(std::initializer_list<NamedStream> assignments) const
```

## What It Does

Gives a catalog with keys added or replaced. The original is unchanged; for in-place writing use `set`.

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The key to add or replace. |
| `value` | The stream to store under it. |
| `expr` | A function from the catalog to the stream, so the new key can be computed from the others. |
| `assignments` | Several keys at once: name and stream pairs. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Add a key from a stream.

<!-- example: kindle/reference/catalog/assign_1.cpp -->
<!-- /example -->

### Example 2

Add a key computed from the whole catalog.

<!-- example: kindle/reference/catalog/assign_2.cpp -->
<!-- /example -->

### Example 3

Several keys at once.

<!-- example: kindle/reference/catalog/assign_3.cpp -->
<!-- /example -->

### Example 4

An existing key is replaced, where it is.

<!-- example: kindle/reference/catalog/assign_4.cpp -->
<!-- /example -->

### Example 5

Keys keep their own lengths; nothing is padded.

<!-- example: kindle/reference/catalog/assign_5.cpp -->
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/assign_6.cpp -->
<!-- /example -->

## See Also

- [`set`](set.md): write in place
- [`insert`](insert.md): add at a position
- [`place`](place.md): add next to a key

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="arrange.html">
    <span class="label">Previous</span>
    <span class="title">arrange</span>
  </a>
  <a class="next-link" href="astype.html">
    <span class="label">Next</span>
    <span class="title">astype</span>
  </a>
</div>

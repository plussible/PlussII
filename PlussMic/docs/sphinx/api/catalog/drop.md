<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 49f3d8402319 -->

# Catalog::drop

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::drop(std::string_view field_name) const
pluss::kindle::Catalog pluss::kindle::Catalog::drop(std::span<const std::string_view> field_names) const
pluss::kindle::Catalog pluss::kindle::Catalog::drop(const std::vector<std::string>& field_names) const
pluss::kindle::Catalog pluss::kindle::Catalog::drop(const NameRange& field_names) const  pluss::detail::with_name_span(field_names, [&](auto names)  drop(names); })
pluss::kindle::Catalog pluss::kindle::Catalog::drop(std::initializer_list<std::string_view> keys) const
```

## What It Does

Removes keys, keeping the others in their order.

## Parameters

| Parameter | Meaning |
|---|---|
| `field_name, field_names, keys` | The key, or keys, to remove. |

## Returns

A new `Catalog` without those keys. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Remove one key.

<!-- example: kindle/reference/catalog/drop_1.cpp -->
<!-- /example -->

### Example 2

Remove several keys.

<!-- example: kindle/reference/catalog/drop_2.cpp -->
<!-- /example -->

### Example 3

A vector of names works the same way.

<!-- example: kindle/reference/catalog/drop_3.cpp -->
<!-- /example -->

### Example 4

A vector of strings too.

<!-- example: kindle/reference/catalog/drop_4.cpp -->
<!-- /example -->

### Example 5

An error: every name must be a key.

<!-- example: kindle/reference/catalog/drop_5.cpp -->
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/drop_6.cpp -->
<!-- /example -->

## See Also

- [`keys`](keys.md): keep the ones named
- [`rename`](rename.md): change names

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="div.html">
    <span class="label">Previous</span>
    <span class="title">div</span>
  </a>
  <a class="next-link" href="drop_duplicates.html">
    <span class="label">Next</span>
    <span class="title">drop_duplicates</span>
  </a>
</div>

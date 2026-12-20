<!-- pluss-hand-authored -->

# Catalog::grep

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::grep(std::string_view field, std::string_view pattern) const
```

## What It Does

Keeps the entries whose text contains a pattern, ignoring capitals. Every key is cut to the same entries.

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The key of text that is searched. |
| `pattern` | The text to look for; it is a plain piece of text, not an expression. |

## Returns

A new `Catalog`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Keep the entries whose text holds the pattern; capitals do not matter.

<!-- example: kindle/reference/catalog/grep_1.cpp -->
<!-- /example -->

### Example 2

A pattern nothing holds gives an empty catalog.

<!-- example: kindle/reference/catalog/grep_2.cpp -->
<!-- /example -->

### Example 3

An empty pattern holds in every entry.

<!-- example: kindle/reference/catalog/grep_3.cpp -->
<!-- /example -->

### Example 4

An error: the key must exist.

<!-- example: kindle/reference/catalog/grep_4.cpp -->
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/grep_5.cpp -->
<!-- /example -->

## See Also

- [`query`](query.md): keep entries by any test
- [`clean`](clean.md): tidy the text

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="get.html">
    <span class="label">Previous</span>
    <span class="title">get</span>
  </a>
  <a class="next-link" href="group.html">
    <span class="label">Next</span>
    <span class="title">group</span>
  </a>
</div>

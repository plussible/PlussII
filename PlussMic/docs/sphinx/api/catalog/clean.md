<!-- pluss-hand-authored -->

# Catalog::clean

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::clean(std::string_view field) const
```

## What It Does

Tidies one key of text: each entry is cut into words, lower-cased, stripped of punctuation and joined with single spaces. Every other key is kept.

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The key to tidy. A key of numbers is first turned into text. |

## Returns

A new `Catalog` with the key replaced; the original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Words are lower-cased, punctuation is dropped and spaces are single.

<!-- example: kindle/reference/catalog/clean_1.cpp -->
<!-- /example -->

### Example 2

Other keys are unchanged.

<!-- example: kindle/reference/catalog/clean_2.cpp -->
<!-- /example -->

### Example 3

A key of numbers is turned into text.

<!-- example: kindle/reference/catalog/clean_3.cpp -->
<!-- /example -->

### Example 4

An error: the key must exist.

<!-- example: kindle/reference/catalog/clean_4.cpp -->
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/clean_5.cpp -->
<!-- /example -->

## See Also

- [`grep`](grep.md): keep entries by pattern
- [`keywords`](keywords.md): count words

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="cast.html">
    <span class="label">Previous</span>
    <span class="title">cast</span>
  </a>
  <a class="next-link" href="clear_cache.html">
    <span class="label">Next</span>
    <span class="title">clear_cache</span>
  </a>
</div>

<!-- pluss-hand-authored -->

# Catalog::keywords

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::keywords(std::string_view field, int top_n = 10) const
```

## What It Does

Counts the words of one key of text, over all entries. The result is a catalog with a `keyword` key and a `count` key.

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The key of text. |
| `top_n` | How many words to keep; default 10. Zero or less keeps every word. |

## Returns

A new `Catalog` with `keyword` and `count`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The words of the key, most common first; ties are in alphabetical order.

<!-- example: kindle/reference/catalog/keywords_1.cpp -->
<!-- /example -->

### Example 2

Only the most common two.

<!-- example: kindle/reference/catalog/keywords_2.cpp -->
<!-- /example -->

### Example 3

A `top_n` of 0 keeps every word.

<!-- example: kindle/reference/catalog/keywords_3.cpp -->
<!-- /example -->

### Example 4

An error: the key must exist.

<!-- example: kindle/reference/catalog/keywords_4.cpp -->
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/keywords_5.cpp -->
<!-- /example -->

## See Also

- [`freq`](freq.md): count whole values
- [`tfidf`](tfidf.md): weigh words by rarity

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="keys.html">
    <span class="label">Previous</span>
    <span class="title">keys</span>
  </a>
  <a class="next-link" href="kindelize.html">
    <span class="label">Next</span>
    <span class="title">kindelize</span>
  </a>
</div>

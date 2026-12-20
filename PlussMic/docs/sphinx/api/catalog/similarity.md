<!-- pluss-hand-authored -->

# Catalog::similarity

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::similarity(std::string_view field1, std::string_view field2, std::string_view method = "cosine") const
```

## What It Does

Compares two keys of text entry by entry: 1 means the same words, 0 no word in common. The result is added as `<first>__<second>_similarity`.

## Parameters

| Parameter | Meaning |
|---|---|
| `field1` | The first key of text. |
| `field2` | The second key of text. |
| `method` | How the words are compared; only `cosine` (default). |

## Returns

A new `Catalog` with the key added.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Cosine similarity of the words of two keys, entry by entry.

<!-- example: kindle/reference/catalog/similarity_1.cpp -->
<!-- /example -->

### Example 2

The method may be named; `cosine` is the one that exists.

<!-- example: kindle/reference/catalog/similarity_2.cpp -->
<!-- /example -->

### Example 3

The new key is named after both keys.

<!-- example: kindle/reference/catalog/similarity_3.cpp -->
<!-- /example -->

### Example 4

An error: only the cosine method exists.

<!-- example: kindle/reference/catalog/similarity_4.cpp -->
<!-- /example -->

### Example 5

An error: the key must exist.

<!-- example: kindle/reference/catalog/similarity_5.cpp -->
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/similarity_6.cpp -->
<!-- /example -->

## See Also

- [`tfidf`](tfidf.md): weigh words
- [`keywords`](keywords.md): count words

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="shuffle.html">
    <span class="label">Previous</span>
    <span class="title">shuffle</span>
  </a>
  <a class="next-link" href="skew.html">
    <span class="label">Next</span>
    <span class="title">skew</span>
  </a>
</div>

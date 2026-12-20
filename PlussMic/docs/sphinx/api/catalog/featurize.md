<!-- pluss-hand-authored -->

# Catalog::featurize

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::featurize(std::string_view field) const
```

## What It Does

Adds two keys that describe one key of text: `<key>_char_len`, the length of each entry in characters, and `<key>_word_count`, the number of words.

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The key of text to describe. |

## Returns

A new `Catalog` with the two keys added.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Two keys are added: the length in characters and the number of words.

<!-- example: kindle/reference/catalog/featurize_1.cpp -->
<!-- /example -->

### Example 2

The original key is kept as it is.

<!-- example: kindle/reference/catalog/featurize_2.cpp -->
<!-- /example -->

### Example 3

An error: the key must exist.

<!-- example: kindle/reference/catalog/featurize_3.cpp -->
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/featurize_4.cpp -->
<!-- /example -->

## See Also

- [`stats`](stats.md): summaries over all entries
- [`clean`](clean.md): tidy the text

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="factor.html">
    <span class="label">Previous</span>
    <span class="title">factor</span>
  </a>
  <a class="next-link" href="ffill.html">
    <span class="label">Next</span>
    <span class="title">ffill</span>
  </a>
</div>

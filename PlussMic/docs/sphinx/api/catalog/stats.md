<!-- pluss-hand-authored -->

# Catalog::stats

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::stats(std::string_view field, std::string_view stat_type) const
```

## What It Does

Computes one summary number for a key of text: its mean, shortest or longest length, the number of entries, or the number of distinct words.

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The key of text. |
| `stat_type` | `mean` (or `avg`), `min`, `max`, `count`, `vocab` (or `vocab_size`). |

## Returns

A new `Catalog` with a `stat` key (the name of the statistic) and a `value` key.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The mean length of an entry in characters.

<!-- example: kindle/reference/catalog/stats_1.cpp -->
<!-- /example -->

### Example 2

`min` and `max` give the shortest and longest entry.

<!-- example: kindle/reference/catalog/stats_2.cpp -->
<!-- /example -->

### Example 3

`count` is the number of entries.

<!-- example: kindle/reference/catalog/stats_3.cpp -->
<!-- /example -->

### Example 4

`vocab` is the number of distinct words over all entries.

<!-- example: kindle/reference/catalog/stats_4.cpp -->
<!-- /example -->

### Example 5

`avg` and `vocab_size` are other names for `mean` and `vocab`.

<!-- example: kindle/reference/catalog/stats_5.cpp -->
<!-- /example -->

### Example 6

An error: the statistic must be one that is known.

<!-- example: kindle/reference/catalog/stats_6.cpp -->
<!-- /example -->

### Example 7

An error: the key must exist.

<!-- example: kindle/reference/catalog/stats_7.cpp -->
<!-- /example -->

### Example 8

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/stats_8.cpp -->
<!-- /example -->

## See Also

- [`featurize`](featurize.md): the same lengths for each entry
- [`keywords`](keywords.md): the words

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="stamp.html">
    <span class="label">Previous</span>
    <span class="title">stamp</span>
  </a>
  <a class="next-link" href="std.html">
    <span class="label">Next</span>
    <span class="title">std</span>
  </a>
</div>

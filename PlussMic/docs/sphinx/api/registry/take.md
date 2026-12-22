<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c3b9517d24c2 -->

# Registry::take

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::take(std::span<const std::int64_t> indices) const
pluss::scribble::Registry pluss::scribble::Registry::take(const std::vector<std::int64_t>& indices) const
```

## What It Does

Picks states by position, in the order given. A position may repeat.

## Parameters

| Parameter | Meaning |
|---|---|
| `indices` | The positions to take, counted from 0. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Entries by position, in the order given.

<!-- example: scribble/reference/registry/take_1.cpp -->
<!-- /example -->

### Example 2

A position may repeat.

<!-- example: scribble/reference/registry/take_2.cpp -->
<!-- /example -->

### Example 3

No positions gives empty tracks.

<!-- example: scribble/reference/registry/take_3.cpp -->
<!-- /example -->

### Example 4

An error: a position past the end is refused.

<!-- example: scribble/reference/registry/take_4.cpp -->
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/take_5.cpp -->
<!-- /example -->

## See Also

- [`slice`](slice.md): a range
- [`sample`](sample.md): random positions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tail.html">
    <span class="label">Previous</span>
    <span class="title">tail</span>
  </a>
  <a class="next-link" href="tally.html">
    <span class="label">Next</span>
    <span class="title">tally</span>
  </a>
</div>

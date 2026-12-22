<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 43df1abdb374 -->

# Registry::slice

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::slice(std::int64_t start, std::int64_t stop) const
```

## What It Does

Keeps the states from `start` up to but not including `stop`, in every track.

## Parameters

| Parameter | Meaning |
|---|---|
| `start` | The first position kept, counted from 0. |
| `stop` | The position after the last one kept. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Entries 1 up to but not including 3.

<!-- example: scribble/reference/registry/slice_1.cpp -->
<!-- /example -->

### Example 2

From the start.

<!-- example: scribble/reference/registry/slice_2.cpp -->
<!-- /example -->

### Example 3

A stop past the end is cut to the end.

<!-- example: scribble/reference/registry/slice_3.cpp -->
<!-- /example -->

### Example 4

An empty range gives empty tracks.

<!-- example: scribble/reference/registry/slice_4.cpp -->
<!-- /example -->

### Example 5

Tracks of different lengths each give what they have.

<!-- example: scribble/reference/registry/slice_5.cpp -->
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/slice_6.cpp -->
<!-- /example -->

## See Also

- [`head`](head.md): the first states
- [`tail`](tail.md): the last
- [`take`](take.md): chosen positions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="skew.html">
    <span class="label">Previous</span>
    <span class="title">skew</span>
  </a>
  <a class="next-link" href="sort.html">
    <span class="label">Next</span>
    <span class="title">sort</span>
  </a>
</div>

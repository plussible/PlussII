<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 39eae28fe7ff -->

# Registry::head

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::head(std::int64_t n = 5) const
```

## What It Does

Keeps the first states of every track.

## Parameters

| Parameter | Meaning |
|---|---|
| `n` | How many states to keep from the front; default 5. Zero keeps none. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The default is five states; a short registry is returned whole.

<!-- example: scribble/reference/registry/head_1.cpp -->
<!-- /example -->

### Example 2

The first two states.

<!-- example: scribble/reference/registry/head_2.cpp -->
<!-- /example -->

### Example 3

Asking for more than there are gives them all.

<!-- example: scribble/reference/registry/head_3.cpp -->
<!-- /example -->

### Example 4

Zero states gives empty tracks.

<!-- example: scribble/reference/registry/head_4.cpp -->
<!-- /example -->

### Example 5

Tracks of different lengths each give what they have within the window.

<!-- example: scribble/reference/registry/head_5.cpp -->
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/head_6.cpp -->
<!-- /example -->

## See Also

- [`tail`](tail.md): the other end
- [`slice`](slice.md): a range
- [`take`](take.md): chosen positions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="has.html">
    <span class="label">Previous</span>
    <span class="title">has</span>
  </a>
  <a class="next-link" href="identity.html">
    <span class="label">Next</span>
    <span class="title">identity</span>
  </a>
</div>

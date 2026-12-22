<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 74a49a69c0ce -->

# Registry::tail

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::tail(std::int64_t n = 5) const
```

## What It Does

Keeps the last states of every track.

## Parameters

| Parameter | Meaning |
|---|---|
| `n` | How many states to keep from the back; default 5. Zero keeps none. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The default is five states; a short registry is returned whole.

<!-- example: scribble/reference/registry/tail_1.cpp -->
<!-- /example -->

### Example 2

The last two states.

<!-- example: scribble/reference/registry/tail_2.cpp -->
<!-- /example -->

### Example 3

Asking for more than there are gives them all.

<!-- example: scribble/reference/registry/tail_3.cpp -->
<!-- /example -->

### Example 4

Zero states gives empty tracks.

<!-- example: scribble/reference/registry/tail_4.cpp -->
<!-- /example -->

### Example 5

Tracks of different lengths each give what they have within the window.

<!-- example: scribble/reference/registry/tail_5.cpp -->
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/tail_6.cpp -->
<!-- /example -->

## See Also

- [`head`](head.md): the other end
- [`slice`](slice.md): a range
- [`take`](take.md): chosen positions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tabelize.html">
    <span class="label">Previous</span>
    <span class="title">tabelize</span>
  </a>
  <a class="next-link" href="take.html">
    <span class="label">Next</span>
    <span class="title">take</span>
  </a>
</div>

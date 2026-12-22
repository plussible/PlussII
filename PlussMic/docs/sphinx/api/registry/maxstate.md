<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: adf6d66a3fc0 -->

# Registry::maxstate

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
std::int64_t pluss::scribble::Registry::maxstate() const
```

## What It Does

Gives the number of states of the longest track.

## Parameters

None.

## Returns

A whole number.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The number of states of the longest track.

<!-- example: scribble/reference/registry/maxstate_1.cpp -->
<!-- /example -->

### Example 2

Tracks of different lengths.

<!-- example: scribble/reference/registry/maxstate_2.cpp -->
<!-- /example -->

### Example 3

One track.

<!-- example: scribble/reference/registry/maxstate_3.cpp -->
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/maxstate_4.cpp -->
<!-- /example -->

## See Also

- [`shape`](shape.md): both counts
- [`empty`](empty.md): whether there is nothing

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="max.html">
    <span class="label">Previous</span>
    <span class="title">max</span>
  </a>
  <a class="next-link" href="mean.html">
    <span class="label">Next</span>
    <span class="title">mean</span>
  </a>
</div>

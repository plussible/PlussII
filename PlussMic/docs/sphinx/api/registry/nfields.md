<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8c4febe03e95 -->

# Registry::nfields

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
std::int64_t pluss::scribble::Registry::nfields() const
```

## What It Does

Gives the number of tracks.

## Parameters

None.

## Returns

A whole number.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The number of tracks.

<!-- example: scribble/reference/registry/nfields_1.cpp -->
<!-- /example -->

### Example 2

Tracks of different lengths.

<!-- example: scribble/reference/registry/nfields_2.cpp -->
<!-- /example -->

### Example 3

One track.

<!-- example: scribble/reference/registry/nfields_3.cpp -->
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/nfields_4.cpp -->
<!-- /example -->

## See Also

- [`shape`](shape.md): both counts
- [`empty`](empty.md): whether there is nothing

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ne.html">
    <span class="label">Previous</span>
    <span class="title">ne</span>
  </a>
  <a class="next-link" href="notinf.html">
    <span class="label">Next</span>
    <span class="title">notinf</span>
  </a>
</div>

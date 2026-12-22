<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 879f78c5f493 -->

# Registry::empty

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
bool pluss::scribble::Registry::empty() const
```

## What It Does

Tells whether the registry has no tracks. A registry whose tracks have no states is not empty.

## Parameters

None.

## Returns

`true` when there are no tracks.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

A registry with data.

<!-- example: scribble/reference/registry/empty_1.cpp -->
<!-- /example -->

### Example 2

A registry with no tracks.

<!-- example: scribble/reference/registry/empty_2.cpp -->
<!-- /example -->

### Example 3

Tracks with no states.

<!-- example: scribble/reference/registry/empty_3.cpp -->
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/empty_4.cpp -->
<!-- /example -->

## See Also

- [`nfields`](nfields.md): count the tracks
- [`shape`](shape.md): both counts

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="duplicated.html">
    <span class="label">Previous</span>
    <span class="title">duplicated</span>
  </a>
  <a class="next-link" href="encode.html">
    <span class="label">Next</span>
    <span class="title">encode</span>
  </a>
</div>

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 60f7519b3236 -->

# Registry::end

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
const_iterator pluss::scribble::Registry::end() const
```

## What It Does

Marks the end of the walk over the track names started by `begin`.

## Parameters

None.

## Returns

A constant iterator one past the last name.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The walk ends after the last track.

<!-- example: scribble/reference/registry/end_1.cpp -->
<!-- /example -->

### Example 2

An empty registry begins at its end.

<!-- example: scribble/reference/registry/end_2.cpp -->
<!-- /example -->

### Example 3

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/end_3.cpp -->
<!-- /example -->

## See Also

- [`begin`](begin.md): the start

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="encode.html">
    <span class="label">Previous</span>
    <span class="title">encode</span>
  </a>
  <a class="next-link" href="eq.html">
    <span class="label">Next</span>
    <span class="title">eq</span>
  </a>
</div>

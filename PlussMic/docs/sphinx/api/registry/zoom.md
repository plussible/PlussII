<!-- pluss-hand-authored -->

# Registry::zoom

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::zoom(std::int64_t state_start, std::int64_t state_stop, std::int64_t field_start, std::int64_t field_stop) const
```

## What It Does

Cuts a block: some states of some tracks, the tracks chosen by position.

## Parameters

| Parameter | Meaning |
|---|---|
| `state_start, state_stop` | The states kept: from `state_start` up to but not including `state_stop`. |
| `field_start, field_stop` | The tracks kept, by position, in the same way. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

A block of states and tracks: states 1 up to 3, tracks 0 up to 1.

<!-- example: scribble/reference/registry/zoom_1.cpp -->
<!-- /example -->

### Example 2

Every track, some states.

<!-- example: scribble/reference/registry/zoom_2.cpp -->
<!-- /example -->

### Example 3

A stop past the end is cut to the end.

<!-- example: scribble/reference/registry/zoom_3.cpp -->
<!-- /example -->

### Example 4

An empty range gives an empty registry.

<!-- example: scribble/reference/registry/zoom_4.cpp -->
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/zoom_5.cpp -->
<!-- /example -->

## See Also

- [`slice`](slice.md): states of every track

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="where.html">
    <span class="label">Previous</span>
    <span class="title">where</span>
  </a>
</div>

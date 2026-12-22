<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f0fdaaab993c -->

# Registry::rename_

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry& pluss::scribble::Registry::rename_(std::string_view from, std::string_view to)
```

## What It Does

Gives a track a new name in place, like `rename` but changing this registry and returning it.

## Parameters

| Parameter | Meaning |
|---|---|
| `from, to` | The old name and the new one. |

## Returns

A reference to this registry.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Rename in place; the registry itself changes.

<!-- example: scribble/reference/registry/rename__1.cpp -->
<!-- /example -->

### Example 2

The call returns the registry, so it chains.

<!-- example: scribble/reference/registry/rename__2.cpp -->
<!-- /example -->

### Example 3

An error: the old name must exist.

<!-- example: scribble/reference/registry/rename__3.cpp -->
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/rename__4.cpp -->
<!-- /example -->

## See Also

- [`rename`](rename.md): a new registry instead

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rename.html">
    <span class="label">Previous</span>
    <span class="title">rename</span>
  </a>
  <a class="next-link" href="reorder.html">
    <span class="label">Next</span>
    <span class="title">reorder</span>
  </a>
</div>

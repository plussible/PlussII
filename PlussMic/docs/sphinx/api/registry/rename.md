<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f5ae6afbc8bf -->

# Registry::rename

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::rename(std::initializer_list<std::pair<std::string_view, std::string_view>> mapping) const
pluss::scribble::Registry pluss::scribble::Registry::rename(const std::unordered_map<std::string, std::string>& mapping) const
pluss::scribble::Registry pluss::scribble::Registry::rename(std::string_view from, std::string_view to) const
```

## What It Does

Gives tracks new names, keeping their order and values.

## Parameters

| Parameter | Meaning |
|---|---|
| `from, to` | The old name and the new one. |
| `mapping` | Several renames at once: old name to new name. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Rename one track.

<!-- example: scribble/reference/registry/rename_1.cpp -->
<!-- /example -->

### Example 2

Rename several at once with a list of pairs.

<!-- example: scribble/reference/registry/rename_2.cpp -->
<!-- /example -->

### Example 3

A map of names works the same way.

<!-- example: scribble/reference/registry/rename_3.cpp -->
<!-- /example -->

### Example 4

An error: the old name must exist.

<!-- example: scribble/reference/registry/rename_4.cpp -->
<!-- /example -->

### Example 5

An error: the new name must not already be a track.

<!-- example: scribble/reference/registry/rename_5.cpp -->
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/rename_6.cpp -->
<!-- /example -->

## See Also

- [`rename_`](rename_.md): rename in place
- [`reorder`](reorder.md): change the order

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="reduce.html">
    <span class="label">Previous</span>
    <span class="title">reduce</span>
  </a>
  <a class="next-link" href="rename_.html">
    <span class="label">Next</span>
    <span class="title">rename_</span>
  </a>
</div>

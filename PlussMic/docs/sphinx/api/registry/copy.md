<!-- pluss-hand-authored -->

# Registry::copy

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::copy() const
```

## What It Does

Makes a separate copy with its own storage. Plain assignment shares storage until one handle is edited; `copy` does not.

## Parameters

None.

## Returns

A new `Registry` with the same contents.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

A copy is independent of the original.

<!-- example: scribble/reference/registry/copy_1.cpp -->
<!-- /example -->

### Example 2

The copy holds the same contents.

<!-- example: scribble/reference/registry/copy_2.cpp -->
<!-- /example -->

### Example 3

The copy does not share storage.

<!-- example: scribble/reference/registry/copy_3.cpp -->
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/copy_4.cpp -->
<!-- /example -->

## See Also

- [`unique`](unique.md): whether storage is shared
- [`equals`](equals.md): compare contents

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="contingency.html">
    <span class="label">Previous</span>
    <span class="title">contingency</span>
  </a>
  <a class="next-link" href="corr.html">
    <span class="label">Next</span>
    <span class="title">corr</span>
  </a>
</div>

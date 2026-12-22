<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 405866cfe223 -->

# Registry::unique

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
bool pluss::scribble::Registry::unique() const noexcept
```

## What It Does

Tells whether this handle is the only one on its storage, so an edit would not be seen by another handle.

## Parameters

None.

## Returns

`true` when the storage is not shared.

## Errors

Never raises.

## Practical Examples

### Example 1

A new registry is the only handle on its storage.

<!-- example: scribble/reference/registry/unique_1.cpp -->
<!-- /example -->

### Example 2

A copy of the handle shares the storage.

<!-- example: scribble/reference/registry/unique_2.cpp -->
<!-- /example -->

### Example 3

A deep copy takes its own storage, so the original is still the only handle on its own.

<!-- example: scribble/reference/registry/unique_3.cpp -->
<!-- /example -->

### Example 4

A registry without a value is not unique; nothing is raised.

<!-- example: scribble/reference/registry/unique_4.cpp -->
<!-- /example -->

## See Also

- [`copy`](copy.md): make a separate copy
- [`identity`](identity.md): tell handles apart

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="unify.html">
    <span class="label">Previous</span>
    <span class="title">unify</span>
  </a>
  <a class="next-link" href="unsqueeze.html">
    <span class="label">Next</span>
    <span class="title">unsqueeze</span>
  </a>
</div>

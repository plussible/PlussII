<!-- pluss-hand-authored -->

# Registry::identity

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
const void* pluss::scribble::Registry::identity() const noexcept
```

## What It Does

Gives an opaque address that is equal for copies of the same handle. Use it only to tell whether two registries are one handle; it is valid as a cache track only while a copy is kept alive.

## Parameters

None.

## Returns

An opaque pointer.

## Errors

Never raises.

## Practical Examples

### Example 1

A handle and its copy are the same handle.

<!-- example: scribble/reference/registry/identity_1.cpp -->
<!-- /example -->

### Example 2

A deep copy is a different handle.

<!-- example: scribble/reference/registry/identity_2.cpp -->
<!-- /example -->

### Example 3

A registry without a value has no handle, so its identity is null; nothing is raised.

<!-- example: scribble/reference/registry/identity_3.cpp -->
<!-- /example -->

## See Also

- [`stamp`](stamp.md): a token for the storage
- [`unique`](unique.md): whether the handle is the only one

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="head.html">
    <span class="label">Previous</span>
    <span class="title">head</span>
  </a>
  <a class="next-link" href="info.html">
    <span class="label">Next</span>
    <span class="title">info</span>
  </a>
</div>

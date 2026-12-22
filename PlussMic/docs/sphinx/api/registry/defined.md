<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3685d9f2e68b -->

# Registry::defined

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
bool pluss::scribble::Registry::defined() const noexcept
```

## What It Does

Tells whether the registry has a value. A registry declared without one, or moved from, is not defined and raises an error when used.

## Parameters

None.

## Returns

`true` when the registry has a value.

## Errors

Never raises.

## Practical Examples

### Example 1

A registry built from tracks.

<!-- example: scribble/reference/registry/defined_1.cpp -->
<!-- /example -->

### Example 2

A registry declared without a value.

<!-- example: scribble/reference/registry/defined_2.cpp -->
<!-- /example -->

### Example 3

A moved-from registry has no value.

<!-- example: scribble/reference/registry/defined_3.cpp -->
<!-- /example -->

### Example 4

A registry with no tracks is still defined.

<!-- example: scribble/reference/registry/defined_4.cpp -->
<!-- /example -->

## See Also

- [`empty`](empty.md): whether it holds data

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="cumsum.html">
    <span class="label">Previous</span>
    <span class="title">cumsum</span>
  </a>
  <a class="next-link" href="derive.html">
    <span class="label">Next</span>
    <span class="title">derive</span>
  </a>
</div>

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a0d3777268d8 -->

# Registry::begin

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
const_iterator pluss::scribble::Registry::begin() const
```

## What It Does

Starts a walk over the track names, so a registry can be used in a range `for`. Together with `end` it visits each track name once, in order.

## Parameters

None.

## Returns

A constant iterator over the names.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Walk the track names.

<!-- example: scribble/reference/registry/begin_1.cpp -->
<!-- /example -->

### Example 2

Use the names to read each stream.

<!-- example: scribble/reference/registry/begin_2.cpp -->
<!-- /example -->

### Example 3

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/begin_3.cpp -->
<!-- /example -->

## See Also

- [`end`](end.md): the end of the walk

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="audit_keys.html">
    <span class="label">Previous</span>
    <span class="title">audit_keys</span>
  </a>
  <a class="next-link" href="bfill.html">
    <span class="label">Next</span>
    <span class="title">bfill</span>
  </a>
</div>

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 959f74fe10d9 -->

# Registry::nstate

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
std::int64_t pluss::scribble::Registry::nstate() const
```

## What It Does

Gives the number of states every track has. It raises for tracks of different lengths: use `minstate` or `maxstate`.

## Parameters

None.

## Returns

A whole number.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The number of states every track has.

<!-- example: scribble/reference/registry/nstate_1.cpp -->
<!-- /example -->

### Example 2

Tracks of different lengths.

<!-- example: scribble/reference/registry/nstate_2.cpp -->
<!-- /example -->

### Example 3

One track.

<!-- example: scribble/reference/registry/nstate_3.cpp -->
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/nstate_4.cpp -->
<!-- /example -->

## See Also

- [`shape`](shape.md): both counts
- [`empty`](empty.md): whether there is nothing

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="notnull.html">
    <span class="label">Previous</span>
    <span class="title">notnull</span>
  </a>
  <a class="next-link" href="nt.html">
    <span class="label">Next</span>
    <span class="title">nt</span>
  </a>
</div>

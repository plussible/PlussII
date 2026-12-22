<!-- pluss-hand-authored -->

# Registry::fingerprint

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
std::uint64_t pluss::scribble::Registry::fingerprint() const
```

## What It Does

Gives a number computed from the track names, their order and every value, so equal contents give equal numbers. It reads all the data once.

## Parameters

None.

## Returns

A 64-bit number.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Two registries built separately with the same tracks and values have the same fingerprint.

<!-- example: scribble/reference/registry/fingerprint_1.cpp -->
<!-- /example -->

### Example 2

Different values give a different fingerprint.

<!-- example: scribble/reference/registry/fingerprint_2.cpp -->
<!-- /example -->

### Example 3

A copy has the same fingerprint.

<!-- example: scribble/reference/registry/fingerprint_3.cpp -->
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/fingerprint_4.cpp -->
<!-- /example -->

## See Also

- [`stamp`](stamp.md): a cheaper token for the same storage
- [`equals`](equals.md): compare two registries

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="filter.html">
    <span class="label">Previous</span>
    <span class="title">filter</span>
  </a>
  <a class="next-link" href="floordiv.html">
    <span class="label">Next</span>
    <span class="title">floordiv</span>
  </a>
</div>

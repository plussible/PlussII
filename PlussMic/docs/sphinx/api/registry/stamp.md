<!-- pluss-hand-authored -->

# Registry::stamp

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
std::uint64_t pluss::scribble::Registry::stamp() const
```

## What It Does

Gives a cheap token for the storage behind the registry: the same for handles that share it while nothing is edited, different for a separate rebuild with the same values. Use it as a cache track while a copy of the registry is kept alive; use `fingerprint` to compare contents.

## Parameters

None.

## Returns

A 64-bit number.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

A registry and a copy of the handle share storage, so the stamp is the same.

<!-- example: scribble/reference/registry/stamp_1.cpp -->
<!-- /example -->

### Example 2

A deep copy has its own storage, so its stamp differs although the contents are equal.

<!-- example: scribble/reference/registry/stamp_2.cpp -->
<!-- /example -->

### Example 3

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/stamp_3.cpp -->
<!-- /example -->

## See Also

- [`fingerprint`](fingerprint.md): compare contents
- [`identity`](identity.md): the handle itself

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="stack.html">
    <span class="label">Previous</span>
    <span class="title">stack</span>
  </a>
  <a class="next-link" href="stats.html">
    <span class="label">Next</span>
    <span class="title">stats</span>
  </a>
</div>

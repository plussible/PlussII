<!-- pluss-hand-authored -->

# Registry::equals

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
bool pluss::scribble::Registry::equals(const pluss::scribble::Registry& other) const
```

## What It Does

Compares two registries: the same tracks in the same order and the same values. With tolerances, numbers that are close enough are equal.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The registry to compare with. |
| `atol, rtol` | Absolute and relative tolerance: two numbers are equal when their difference is at most `atol + rtol * |other|`. Without them the numbers must match exactly. |

## Returns

`true` when the registries are equal.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Equal contents.

<!-- example: scribble/reference/registry/equals_1.cpp -->
<!-- /example -->

### Example 2

Different values.

<!-- example: scribble/reference/registry/equals_2.cpp -->
<!-- /example -->

### Example 3

Values closer than the tolerances count as equal.

<!-- example: scribble/reference/registry/equals_3.cpp -->
<!-- /example -->

### Example 4

Different track order is not equal.

<!-- example: scribble/reference/registry/equals_4.cpp -->
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/equals_5.cpp -->
<!-- /example -->

## See Also

- [`fingerprint`](fingerprint.md): a number for the contents
- [`compare`](compare.md): show the differences

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="eq.html">
    <span class="label">Previous</span>
    <span class="title">eq</span>
  </a>
  <a class="next-link" href="exp.html">
    <span class="label">Next</span>
    <span class="title">exp</span>
  </a>
</div>

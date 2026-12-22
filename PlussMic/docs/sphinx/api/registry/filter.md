<!-- pluss-hand-authored -->

# Registry::filter

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::filter(const pluss::scribble::Slot& condition) const
pluss::scribble::Registry pluss::scribble::Registry::filter(const pluss::Series& condition) const
```

## What It Does

Keeps the states where the condition is true, from every track at once. Same result as `where`.

## Parameters

| Parameter | Meaning |
|---|---|
| `condition` | A Bool `Series` with one flag per state. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Entries where the flag is true.

<!-- example: scribble/reference/registry/filter_1.cpp -->
<!-- /example -->

### Example 2

A condition built from the data itself.

<!-- example: scribble/reference/registry/filter_2.cpp -->
<!-- /example -->

### Example 3

All false gives empty tracks.

<!-- example: scribble/reference/registry/filter_3.cpp -->
<!-- /example -->

### Example 4

An error: the condition must have as many states as the registry.

<!-- example: scribble/reference/registry/filter_4.cpp -->
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/filter_5.cpp -->
<!-- /example -->

## See Also

- [`where`](where.md): the same
- [`mask`](mask.md): keep the shape, blank the rest

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillposinf.html">
    <span class="label">Previous</span>
    <span class="title">fillposinf</span>
  </a>
  <a class="next-link" href="fingerprint.html">
    <span class="label">Next</span>
    <span class="title">fingerprint</span>
  </a>
</div>

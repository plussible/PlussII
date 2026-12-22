<!-- pluss-hand-authored -->

# Registry::contains

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
bool pluss::scribble::Registry::contains(std::string_view key) const
```

## What It Does

Tells whether the registry has a track of this name.

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The name to look for; case counts. |

## Returns

`true` when the track exists.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

A track that exists.

<!-- example: scribble/reference/registry/contains_1.cpp -->
<!-- /example -->

### Example 2

A track that does not.

<!-- example: scribble/reference/registry/contains_2.cpp -->
<!-- /example -->

### Example 3

Names are exact: case counts.

<!-- example: scribble/reference/registry/contains_3.cpp -->
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/contains_4.cpp -->
<!-- /example -->

## See Also

- [`get`](get.md): read it if present
- [`has`](has.md): test the values, not the names

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="conform.html">
    <span class="label">Previous</span>
    <span class="title">conform</span>
  </a>
  <a class="next-link" href="contains_all.html">
    <span class="label">Next</span>
    <span class="title">contains_all</span>
  </a>
</div>

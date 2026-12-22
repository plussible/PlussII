<!-- pluss-hand-authored -->

# Registry::info_string

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
std::string pluss::scribble::Registry::info_string() const
```

## What It Does

Gives the text that `info` prints, as a string.

## Parameters

None.

## Returns

The summary as a string.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The text as a string.

<!-- example: scribble/reference/registry/info_string_1.cpp -->
<!-- /example -->

### Example 2

Tracks of different kinds.

<!-- example: scribble/reference/registry/info_string_2.cpp -->
<!-- /example -->

### Example 3

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/info_string_3.cpp -->
<!-- /example -->

## See Also

- [`info`](info.md): print it
- [`to_string`](to_string.md): the registry as text

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="info.html">
    <span class="label">Previous</span>
    <span class="title">info</span>
  </a>
  <a class="next-link" href="insert.html">
    <span class="label">Next</span>
    <span class="title">insert</span>
  </a>
</div>

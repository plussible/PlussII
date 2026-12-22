<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: adfc335854d0 -->

# Registry::to_string

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
std::string pluss::scribble::Registry::to_string() const
```

## What It Does

Gives the text that printing the registry shows.

## Parameters

None.

## Returns

The text as a string.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The registry as text.

<!-- example: scribble/reference/registry/to_string_1.cpp -->
<!-- /example -->

### Example 2

With a title.

<!-- example: scribble/reference/registry/to_string_2.cpp -->
<!-- /example -->

### Example 3

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/to_string_3.cpp -->
<!-- /example -->

## See Also

- [`show`](show.md): print it
- [`info_string`](info_string.md): a summary

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="to_json.html">
    <span class="label">Previous</span>
    <span class="title">to_json</span>
  </a>
  <a class="next-link" href="top.html">
    <span class="label">Next</span>
    <span class="title">top</span>
  </a>
</div>

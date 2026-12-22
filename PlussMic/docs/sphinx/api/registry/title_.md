<!-- pluss-hand-authored -->

# Registry::title_

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry& pluss::scribble::Registry::title_(std::string title)
```

## What It Does

Sets the display title in place, like `title` but changing this registry and returning it.

## Parameters

| Parameter | Meaning |
|---|---|
| `title` | The new title. |

## Returns

A reference to this registry.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Set the title in place.

<!-- example: scribble/reference/registry/title__1.cpp -->
<!-- /example -->

### Example 2

The call returns the registry, so it chains.

<!-- example: scribble/reference/registry/title__2.cpp -->
<!-- /example -->

### Example 3

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/title__3.cpp -->
<!-- /example -->

## See Also

- [`title`](title.md): a new registry instead

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="title.html">
    <span class="label">Previous</span>
    <span class="title">title</span>
  </a>
  <a class="next-link" href="tl.html">
    <span class="label">Next</span>
    <span class="title">tl</span>
  </a>
</div>

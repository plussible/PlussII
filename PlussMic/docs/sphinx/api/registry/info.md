<!-- pluss-hand-authored -->

# Registry::info

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
void pluss::scribble::Registry::info() const
```

## What It Does

Prints the registry as text to standard output: its tracks, and for each its kind, element type, length and a preview. The text is the same as `std::cout << registry`.

## Parameters

None.

## Returns

Nothing; the summary goes to standard output.

## Errors

Never raises.

## Practical Examples

### Example 1

The summary: one line per track.

<!-- example: scribble/reference/registry/info_1.cpp -->
<!-- /example -->

### Example 2

Tracks of different kinds.

<!-- example: scribble/reference/registry/info_2.cpp -->
<!-- /example -->

### Example 3

A registry without a value prints as undefined; nothing is raised.

<!-- example: scribble/reference/registry/info_3.cpp -->
<!-- /example -->

## See Also

- [`info_string`](info_string.md): the same as text
- [`show`](show.md): open the viewer

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="identity.html">
    <span class="label">Previous</span>
    <span class="title">identity</span>
  </a>
  <a class="next-link" href="info_string.html">
    <span class="label">Next</span>
    <span class="title">info_string</span>
  </a>
</div>

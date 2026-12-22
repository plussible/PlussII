<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 273d577926cc -->

# Registry::show

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
void pluss::scribble::Registry::show(std::ostream& os) const
void pluss::scribble::Registry::show() const
```

## What It Does

Shows the registry. With a stream it writes the text to that stream. With no stream it opens the viewer, one card per track, or an inline grid in a notebook, and writes the text to standard output only when no window is available.

## Parameters

| Parameter | Meaning |
|---|---|
| `os` | The stream to write the text to; without it the viewer is used. |

## Returns

Nothing.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Print to standard output.

<!-- example: scribble/reference/registry/show_1.cpp -->
<!-- /example -->

### Example 2

With no stream the registry goes to the viewer, not to standard output, so this run prints nothing here.

<!-- example: scribble/reference/registry/show_2.cpp -->
<!-- /example -->

### Example 3

Print into text.

<!-- example: scribble/reference/registry/show_3.cpp -->
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/show_4.cpp -->
<!-- /example -->

## See Also

- [`display`](display.md): print text
- [`to_string`](to_string.md): the same as text

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="shift.html">
    <span class="label">Previous</span>
    <span class="title">shift</span>
  </a>
  <a class="next-link" href="shownull.html">
    <span class="label">Next</span>
    <span class="title">shownull</span>
  </a>
</div>

<!-- pluss-hand-authored -->

# Nexus::show

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
void pluss::bundle::Nexus::show(const pluss::table::display::DisplayOptions& options = {}) const
void pluss::bundle::Nexus::show(std::ostream& os, const pluss::table::display::DisplayOptions& options = {}) const
```

## What It Does

Writes the text of the nexus, the same as [`to_string`](to_string.md), to a stream: to standard output when no stream is given.

## Parameters

| Parameter | Meaning |
|---|---|
| `os` | The output stream to write the text to; standard output when left out. |
| `options` | A `pluss::table::display::DisplayOptions`; see [`to_string`](to_string.md). |

## Returns

Nothing (`void`).

## Errors

None: a nexus declared without a value shows as undefined.

## Practical Examples

### Example 1

Write the text to standard output.

<!-- example: bundle/reference/nexus/show_1.cpp -->
<!-- /example -->

### Example 2

To a stream.

<!-- example: bundle/reference/nexus/show_2.cpp -->
<!-- /example -->

### Example 3

A stream and options together.

<!-- example: bundle/reference/nexus/show_3.cpp -->
<!-- /example -->

### Example 4

Write to any output stream, here a string buffer.

<!-- example: bundle/reference/nexus/show_4.cpp -->
<!-- /example -->

### Example 5

A nexus without a value shows as undefined.

<!-- example: bundle/reference/nexus/show_5.cpp -->
<!-- /example -->

## See Also

- [`to_string`](to_string.md): the text as a string

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="select.html">
    <span class="label">Previous</span>
    <span class="title">select</span>
  </a>
  <a class="next-link" href="size.html">
    <span class="label">Next</span>
    <span class="title">size</span>
  </a>
</div>

<!-- pluss-hand-authored -->

# Nexus::to_string

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
std::string pluss::bundle::Nexus::to_string(const pluss::table::display::DisplayOptions& options = {}) const
```

## What It Does

Gives the nexus as text: the number of tables and, for each, its name, cases and features. The text ends with a line break, and `operator<<` writes exactly this text.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | A `pluss::table::display::DisplayOptions`. It is accepted so the call matches the other containers; the text of a nexus is the same whatever it holds. |

## Returns

A `std::string`.

## Errors

None: a nexus declared without a value gives the text of an undefined nexus.

## Practical Examples

### Example 1

The text of a three-table nexus.

<!-- example: bundle/reference/nexus/to_string_1.cpp -->
<!-- /example -->

### Example 2

`operator<<` writes the same text.

<!-- example: bundle/reference/nexus/to_string_2.cpp -->
<!-- /example -->

### Example 3

A nexus with no tables.

<!-- example: bundle/reference/nexus/to_string_3.cpp -->
<!-- /example -->

### Example 4

Options given explicitly: the text does not depend on them.

<!-- example: bundle/reference/nexus/to_string_4.cpp -->
<!-- /example -->

### Example 5

A nexus without a value gives the text of an undefined nexus.

<!-- example: bundle/reference/nexus/to_string_5.cpp -->
<!-- /example -->

## See Also

- [`show`](show.md): write the text to a stream

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="to_atlas.html">
    <span class="label">Previous</span>
    <span class="title">to_atlas</span>
  </a>
  <a class="next-link" href="unique.html">
    <span class="label">Next</span>
    <span class="title">unique</span>
  </a>
</div>

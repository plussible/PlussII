<!-- pluss-hand-authored -->

# Nexus::graph

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
pluss::table::DataFrame pluss::bundle::Nexus::graph() const
```

## What It Does

Lists the relationships as a table: their names, tables, keys, cardinality and flags. It is what [`save`](save.md) writes to `graph.csv`, and the same information as [`relationships`](relationships.md) in table form.

## Parameters

None.

## Returns

A `DataFrame` with one case for each relationship and the features `name`, `left`, `right`, `keys`, `cardinality`, `left_optional`, `right_optional`, `enforced`, `confidence`, `status` and `note`.

## Errors

Raises `pluss::Error` when the nexus was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Each relationship, its tables and keys.

<!-- example: bundle/reference/nexus/graph_1.cpp -->
<!-- /example -->

### Example 2

Cardinality and flags.

<!-- example: bundle/reference/nexus/graph_2.cpp -->
<!-- /example -->

### Example 3

No relationships give no lines.

<!-- example: bundle/reference/nexus/graph_3.cpp -->
<!-- /example -->

### Example 4

Declared status and confidence.

<!-- example: bundle/reference/nexus/graph_4.cpp -->
<!-- /example -->

### Example 5

An error: a nexus without a value cannot be used.

<!-- example: bundle/reference/nexus/graph_5.cpp -->
<!-- /example -->

## See Also

- [`relationships`](relationships.md): the same as a list
- [`schema`](schema.md): the tables
- [`save`](save.md): write it to a folder

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="grain_audit.html">
    <span class="label">Previous</span>
    <span class="title">grain_audit</span>
  </a>
  <a class="next-link" href="has.html">
    <span class="label">Next</span>
    <span class="title">has</span>
  </a>
</div>

<!-- pluss-hand-authored -->

# Nexus::schema

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
pluss::table::DataFrame pluss::bundle::Nexus::schema() const
```

## What It Does

Describes the structure of the nexus, one line for each table: its shape, its features and their types, and what the metadata says about it (grain, primary and candidate keys, time field, labels, source, provenance and note). It is what [`save`](save.md) writes to `schema.csv`.

## Parameters

None.

## Returns

A `DataFrame` with one case for each table and the features `table`, `rows`, `cols`, `feats`, `dtypes`, `grain`, `pkey`, `ckeys`, `time`, `labels`, `source`, `provenance`, `note` and `fingerprint`.

## Errors

Raises `pluss::Error` when the nexus was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The features and their types.

<!-- example: bundle/reference/nexus/schema_1.cpp -->
<!-- /example -->

### Example 2

What the metadata says.

<!-- example: bundle/reference/nexus/schema_2.cpp -->
<!-- /example -->

### Example 3

Without metadata the descriptive fields are empty.

<!-- example: bundle/reference/nexus/schema_3.cpp -->
<!-- /example -->

### Example 4

The shape.

<!-- example: bundle/reference/nexus/schema_4.cpp -->
<!-- /example -->

### Example 5

An error: a nexus without a value cannot be used.

<!-- example: bundle/reference/nexus/schema_5.cpp -->
<!-- /example -->

## See Also

- [`graph`](graph.md): the relationships
- [`save`](save.md): write it to a folder
- [`profile`](profile.md): a report on the tables

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="scan.html">
    <span class="label">Previous</span>
    <span class="title">scan</span>
  </a>
  <a class="next-link" href="select.html">
    <span class="label">Next</span>
    <span class="title">select</span>
  </a>
</div>

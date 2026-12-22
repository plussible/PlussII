<!-- pluss-hand-authored -->

# Nexus::profile

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
pluss::table::DataFrame pluss::bundle::Nexus::profile() const
```

## What It Does

Describes each table in depth: shape, how many cells are missing, whether metadata is declared and how complete it is, the primary key and how well it holds, how many relationships touch the table, the time field and a fingerprint of the table. [`summary`](summary.md) is the short form.

## Parameters

None.

## Returns

A `DataFrame` with one case for each table and the features `table`, `rows`, `cols`, `null_cells`, `null_frac`, `meta_score`, `meta_ready`, `primary_key`, `key_missing_rows`, `key_duplicate_rows`, `links`, `left_links`, `right_links`, `time_field` and `fingerprint`.

## Errors

Raises `pluss::Error` when the nexus was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Shape and links of each table.

<!-- example: bundle/reference/nexus/profile_1.cpp -->
<!-- /example -->

### Example 2

Primary keys and how well they hold.

<!-- example: bundle/reference/nexus/profile_2.cpp -->
<!-- /example -->

### Example 3

Missing cells.

<!-- example: bundle/reference/nexus/profile_3.cpp -->
<!-- /example -->

### Example 4

Metadata declared or not.

<!-- example: bundle/reference/nexus/profile_4.cpp -->
<!-- /example -->

### Example 5

Without metadata every table is not ready.

<!-- example: bundle/reference/nexus/profile_5.cpp -->
<!-- /example -->

### Example 6

A key that repeats shows in the counts.

<!-- example: bundle/reference/nexus/profile_6.cpp -->
<!-- /example -->

### Example 7

An error: a nexus without a value cannot be used.

<!-- example: bundle/reference/nexus/profile_7.cpp -->
<!-- /example -->

## See Also

- [`summary`](summary.md): the short form
- [`scan`](scan.md): tables and relationships
- [`schema`](schema.md): the declared structure

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="plan.html">
    <span class="label">Previous</span>
    <span class="title">plan</span>
  </a>
  <a class="next-link" href="pull.html">
    <span class="label">Next</span>
    <span class="title">pull</span>
  </a>
</div>

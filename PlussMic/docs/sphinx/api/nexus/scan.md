<!-- pluss-hand-authored -->

# Nexus::scan

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
pluss::table::DataFrame pluss::bundle::Nexus::scan() const
```

## What It Does

Checks the whole nexus and gives one line for each table and each relationship: the key signature, the counts of missing, repeated and orphaned cases, whether it is valid, its declared and computed status and how ready its metadata is. On the line of a table the orphan counts are -1, because orphans belong to relationships. [`audit`](audit.md) with no argument is the same call.

## Parameters

None.

## Returns

A `DataFrame` with one case for each table and then for each relationship, and the features `kind`, `name`, `left`, `right`, `key_signature`, `rows`, `cols`, `left_missing_rows`, `right_missing_rows`, `left_duplicate_rows`, `right_duplicate_rows`, `left_orphans`, `right_orphans`, `valid`, `declared_status`, `computed_status`, `meta_score`, `meta_ready`, `confidence` and `note`.

## Errors

Raises `pluss::Error` when the nexus was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Every table and relationship, and whether each is valid.

<!-- example: bundle/reference/nexus/scan_1.cpp -->
<!-- /example -->

### Example 2

Counts of orphans for each relationship.

<!-- example: bundle/reference/nexus/scan_2.cpp -->
<!-- /example -->

### Example 3

The statuses.

<!-- example: bundle/reference/nexus/scan_3.cpp -->
<!-- /example -->

### Example 4

How many lines: three tables and two relationships.

<!-- example: bundle/reference/nexus/scan_4.cpp -->
<!-- /example -->

### Example 5

Without metadata or relationships only the tables are listed.

<!-- example: bundle/reference/nexus/scan_5.cpp -->
<!-- /example -->

### Example 6

An error: a nexus without a value cannot be used.

<!-- example: bundle/reference/nexus/scan_6.cpp -->
<!-- /example -->

## See Also

- [`audit`](audit.md): the same call
- [`profile`](profile.md): more about each table
- [`relationship_audit`](relationship_audit.md): one relationship in depth

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="save.html">
    <span class="label">Previous</span>
    <span class="title">save</span>
  </a>
  <a class="next-link" href="schema.html">
    <span class="label">Next</span>
    <span class="title">schema</span>
  </a>
</div>

<!-- pluss-hand-authored -->

# Nexus::summary

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
pluss::table::DataFrame pluss::bundle::Nexus::summary() const
```

## What It Does

Gives one line for each table: its name, how many cases it has and how many features. It is the quickest look at what a nexus holds; [`profile`](profile.md) goes further.

## Parameters

None.

## Returns

A `DataFrame` with the features `table`, `ncases` and `nfeatures`, one case for each table in the order of the nexus.

## Errors

Raises `pluss::Error` when the nexus was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Three tables.

<!-- example: bundle/reference/nexus/summary_1.cpp -->
<!-- /example -->

### Example 2

The order is the order of the nexus.

<!-- example: bundle/reference/nexus/summary_2.cpp -->
<!-- /example -->

### Example 3

Read the counts.

<!-- example: bundle/reference/nexus/summary_3.cpp -->
<!-- /example -->

### Example 4

A nexus with no tables gives no lines.

<!-- example: bundle/reference/nexus/summary_4.cpp -->
<!-- /example -->

### Example 5

An error: a nexus without a value cannot be used.

<!-- example: bundle/reference/nexus/summary_5.cpp -->
<!-- /example -->

## See Also

- [`profile`](profile.md): more about each table
- [`scan`](scan.md): the tables and the relationships together
- [`size`](size.md): only the count of tables

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="stores.html">
    <span class="label">Previous</span>
    <span class="title">stores</span>
  </a>
  <a class="next-link" href="table_meta.html">
    <span class="label">Next</span>
    <span class="title">table_meta</span>
  </a>
</div>

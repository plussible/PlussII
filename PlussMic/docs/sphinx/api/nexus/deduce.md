<!-- pluss-hand-authored -->

# Nexus::deduce

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
pluss::table::DataFrame pluss::bundle::Nexus::deduce(double min_confidence = 0.5) const
```

## What It Does

Looks for relationships that are not declared. It compares the feature names of the tables, keeps the pairs where one side is unique, and gives each proposal a confidence. Nothing is added to the nexus: declare the ones you accept with [`add_relationship`](add_relationship.md).

## Parameters

| Parameter | Meaning |
|---|---|
| `min_confidence` | The lowest confidence to report, from 0 to 1. Raising it keeps only the surest proposals. |

## Returns

A `DataFrame` with one case for each proposal and the features `name`, `left`, `right`, `left_key`, `right_key`, `cardinality`, `left_unique`, `right_unique`, `left_declared`, `right_declared`, `confidence` and `basis`.

## Errors

Raises `pluss::Error` when `min_confidence` is outside 0 to 1, and when the nexus was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Proposals for the three tables.

<!-- example: bundle/reference/nexus/deduce_1.cpp -->
<!-- /example -->

### Example 2

The basis of each proposal.

<!-- example: bundle/reference/nexus/deduce_2.cpp -->
<!-- /example -->

### Example 3

A higher bar leaves fewer proposals.

<!-- example: bundle/reference/nexus/deduce_3.cpp -->
<!-- /example -->

### Example 4

A bar between the two confidences keeps only the surer proposal.

<!-- example: bundle/reference/nexus/deduce_4.cpp -->
<!-- /example -->

### Example 5

With the metadata declared the keys are known.

<!-- example: bundle/reference/nexus/deduce_5.cpp -->
<!-- /example -->

### Example 6

Two tables with nothing in common give no proposals.

<!-- example: bundle/reference/nexus/deduce_6.cpp -->
<!-- /example -->

### Example 7

An error: the bar is outside 0 to 1.

<!-- example: bundle/reference/nexus/deduce_7.cpp -->
<!-- /example -->

### Example 8

An error: a nexus without a value cannot be used.

<!-- example: bundle/reference/nexus/deduce_8.cpp -->
<!-- /example -->

## See Also

- [`add_relationship`](add_relationship.md): declare one
- [`scan`](scan.md): check what is declared

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="check.html">
    <span class="label">Previous</span>
    <span class="title">check</span>
  </a>
  <a class="next-link" href="defined.html">
    <span class="label">Next</span>
    <span class="title">defined</span>
  </a>
</div>

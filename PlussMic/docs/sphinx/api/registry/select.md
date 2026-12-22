<!-- pluss-hand-authored -->

# Registry::select

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
static pluss::scribble::Registry pluss::scribble::Registry::select(pluss::msharp::RangeView::Of<pluss::table::Shelf> conditions, pluss::msharp::RangeView::Of<pluss::scribble::Registry> choices, const pluss::scribble::Registry& default_value)
static pluss::scribble::Registry pluss::scribble::Registry::select(std::initializer_list<pluss::table::Shelf> conditions, std::initializer_list<pluss::scribble::Registry> choices, const pluss::scribble::Registry& default_value)
```

## What It Does

Builds a registry by choosing, state by state, from several registries: the first whose condition is true, else the default.

## Parameters

| Parameter | Meaning |
|---|---|
| `conditions` | One Bool column per choice, tried in order; each has one flag per state. |
| `choices` | The registries to take from, one per condition, with the same tracks as the default. |
| `default_value` | The registry used where no condition is true. |

## Returns

A new `Registry` with the tracks of the default.

## Errors

Raises `pluss::Error` when there are no choices, the number of conditions differs from the number of choices, the tracks differ, or a condition does not have one flag per state.

## Practical Examples

### Example 1

Choose each state from the first choice whose condition is true.

<!-- example: scribble/reference/registry/select_1.cpp -->
<!-- /example -->

### Example 2

Several conditions are tried in order.

<!-- example: scribble/reference/registry/select_2.cpp -->
<!-- /example -->

### Example 3

An error: every choice needs the same tracks as the default.

<!-- example: scribble/reference/registry/select_3.cpp -->
<!-- /example -->

### Example 4

An error: a condition must have one flag per state.

<!-- example: scribble/reference/registry/select_4.cpp -->
<!-- /example -->

## See Also

- [`where`](where.md): keep the states that pass
- [`mask`](mask.md): blank the states that fail

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="search.html">
    <span class="label">Previous</span>
    <span class="title">search</span>
  </a>
  <a class="next-link" href="set.html">
    <span class="label">Next</span>
    <span class="title">set</span>
  </a>
</div>

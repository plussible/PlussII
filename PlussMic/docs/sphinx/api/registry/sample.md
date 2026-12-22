<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 21815157b626 -->

# Registry::sample

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::sample(std::int64_t n, std::optional<std::uint64_t> random_state = std::nullopt) const
```

## What It Does

Picks `n` states at random without repeating one, keeping the states whole across tracks.

## Parameters

| Parameter | Meaning |
|---|---|
| `n` | How many states to pick; more than there are gives all of them. |
| `random_state` | A seed. The same seed gives the same choice; without it the choice differs from run to run. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Two states chosen at random; the same seed gives the same choice.

<!-- example: scribble/reference/registry/sample_1.cpp -->
<!-- /example -->

### Example 2

The same seed again gives the same states.

<!-- example: scribble/reference/registry/sample_2.cpp -->
<!-- /example -->

### Example 3

A different seed may choose differently.

<!-- example: scribble/reference/registry/sample_3.cpp -->
<!-- /example -->

### Example 4

Asking for more than there are gives all of them, in random order; the states kept are counted.

<!-- example: scribble/reference/registry/sample_4.cpp -->
<!-- /example -->

### Example 5

An error: a negative count is refused.

<!-- example: scribble/reference/registry/sample_5.cpp -->
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/sample_6.cpp -->
<!-- /example -->

## See Also

- [`take`](take.md): chosen positions
- [`shuffle`](shuffle.md): reorder every state

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rxor.html">
    <span class="label">Previous</span>
    <span class="title">rxor</span>
  </a>
  <a class="next-link" href="save_as.html">
    <span class="label">Next</span>
    <span class="title">save_as</span>
  </a>
</div>

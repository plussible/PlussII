# Axel::relabel_depth

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
Axel Axel::relabel_depth(const Slot& labels)
```

## What It Does

Changes names or labels only. The underlying payload values, row order, and aligned structure stay the same.

## Parameters

**labels**

Optional integer labels assigned to the output buckets. Leave empty to let PlussMic use `0, 1, 2, ...`.

## Returns

`Axel`
    Value produced by this call.

## Examples

Example 1. Use the overload whose parameter combination matches the data you already have and the amount of control you want over the result.

```cpp
auto r0 = pluss::scribble::Registry({
    {"ids", pluss::scribble::Slot({pluss::make_series(1), pluss::make_series(2)})},
});
auto r1 = pluss::scribble::Registry({
    {"ids", pluss::scribble::Slot({pluss::make_series(3), pluss::make_series(4)})},
});
auto axel = pluss::scribble::Axel({r0, r1});

auto out = axel.relabel_depth();
```

### Output

```text
The call completes and returns the contract described under Output.
```


<div class="pluss-inline-prev-next">
  <a class="prev-link" href="registry.html">
    <span class="label">Previous</span>
    <span class="title">registry</span>
  </a>
  <a class="next-link" href="rename.html">
    <span class="label">Next</span>
    <span class="title">rename</span>
  </a>
</div>

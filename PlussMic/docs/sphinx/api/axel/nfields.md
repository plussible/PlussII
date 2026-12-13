# Axel::nfields

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
std::int64_t Axel::nfields()
```

## What It Does

Returns a size/count summary for the current object without changing it.

## Parameters

`None`

## Returns

`std::int64_t`
    Integer count, size, or positional result.

## Examples

Example 1. Call the simplest overload.

```cpp
auto r0 = pluss::scribble::Registry({
    {"ids", pluss::scribble::Slot({pluss::make_series(1), pluss::make_series(2)})},
});
auto r1 = pluss::scribble::Registry({
    {"ids", pluss::scribble::Slot({pluss::make_series(3), pluss::make_series(4)})},
});
auto axel = pluss::scribble::Axel({r0, r1});

auto out = axel.nfields();
```

### Output

```text
The call completes and returns the contract described under Output.
```


<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ndistinct.html">
    <span class="label">Previous</span>
    <span class="title">ndistinct</span>
  </a>
  <a class="next-link" href="notinf.html">
    <span class="label">Next</span>
    <span class="title">notinf</span>
  </a>
</div>

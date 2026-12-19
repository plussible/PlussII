<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 32b918499de5 -->

# Catalog::var

[Back to Catalog API Reference](../../catalog_api_reference)

## Signatures

```cpp
Stream Catalog::var() const
Stream Catalog::var(pluss::kindle::Axis axis) const
Stream Catalog::var(const pluss::kindle::CatalogReduceOptions& options) const
```

## What It Does

Returns a Stream of variance estimates, either one result per key (`Axis::Entry`)
or one result per aligned entry across the selected numeric keys (`Axis::Key`).

## Options

`CatalogReduceOptions::unbiased` controls the divisor:

- `true` uses sample variance (`ddof = 1`)
- `false` uses population variance (`ddof = 0`)

## See Also

- [`Catalog::std`](std.md)
- [`Catalog::mean`](mean.md)

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="update.html">
    <span class="label">Previous</span>
    <span class="title">update</span>
  </a>
  <a class="next-link" href="view.html">
    <span class="label">Next</span>
    <span class="title">view</span>
  </a>
</div>

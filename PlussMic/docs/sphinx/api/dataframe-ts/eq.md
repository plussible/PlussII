<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 11624c6e659d -->

# DataFrameTsAccessor::eq

[Back to DataFrameTsAccessor API Reference](../../dataframe_ts_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameTsAccessor::eq(const DataFrame& other, TsAlignMode mode = TsAlignMode::Exact) const
```

## What It Does

Compares every bound feature against `other` for equality, first aligning `other`'s
rows onto this accessor's own time axis according to `mode` — the same alignment
model used by [`add()`](add.md), [`sub()`](sub.md), [`mul()`](mul.md), and
[`div()`](div.md), just with an equality comparison instead of an arithmetic
operator. For each bound feature name, `other` must have a same-named feature; that
feature's values are aligned onto this accessor's axis (producing `NULL` wherever no
match is found), then compared elementwise for equality with the bound feature's own
values.

- The result's case labels are always this accessor's own axis — `other`'s rows
  that don't get matched (under `Exact`) or contribute (under
  `Backward`/`Forward`/`Nearest`) never introduce new rows.
- An unmatched row compares to `NULL`, not `false` — absence of a comparable value
  is distinct from the values being unequal.
- Every bound feature must have a same-named counterpart on `other`, or the call
  throws the same `"DataFrameTsAccessor::binary: right frame is missing feature
  '<name>'"` message shared by every arithmetic and comparison overload in this
  family.

## Parameters

**other** (`const DataFrame&`)

The right-hand frame. Must contain a feature with the same name as every feature
currently bound on this accessor.

**mode** (`TsAlignMode`, default `Exact`)

How `other`'s rows are matched onto this accessor's time axis:

- **`Exact`**: only rows whose axis tick matches exactly are paired; everything
  else is `NULL`.
- **`Backward`**: each row is paired with `other`'s most recent value at or before
  its own tick.
- **`Forward`**: each row is paired with `other`'s next value at or after its own
  tick.
- **`Nearest`**: each row is paired with whichever of `other`'s values is closest in
  time, before or after.

## Returns

`DataFrame`
    A new frame, same shape and case labels as this accessor's bound features, with
    each feature replaced by a `Bool` column: `true` where the aligned values are
    equal, `false` where they differ, `NULL` where no aligned value exists.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Compare two frames whose time axes don't fully overlap, using the default `Exact` alignment.

<!-- example: table/reference/dataframe_ts/eq_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto left = DataFrame(
      {{"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-05T00:00:00Z"})));

  auto right = DataFrame(
      {{"sales", Shelf(pluss::make_series({100.0, 5.0, 3.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z"})));

  auto out = left.ts().eq(right);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==================
           | sales
------------------
2024-01-01 | true 
2024-01-02 | false
2024-01-05 | NULL 
------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

`other` is missing a same-named feature, to see the call throw.

<!-- example: table/reference/dataframe_ts/eq_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto left = DataFrame(
      {{"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-05T00:00:00Z"})));
  auto other_missing = DataFrame(
      {{"units", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z"})));

  try {
    auto out = left.ts().eq(other_missing);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
DataFrameTsAccessor::binary: right frame is missing feature 'sales'
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_ts/eq_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto left = DataFrame(
      {{"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-05T00:00:00Z"})));

  auto right = DataFrame(
      {{"sales", Shelf(pluss::make_series({100.0, 5.0, 3.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z"})));
  DataFrame bad;
  try {
    auto out = bad.ts().eq(right);
  } catch (const pluss::Error& e) {
    std::cout << "eq: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
eq: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameTsAccessor::ne`](ne.md), [`DataFrameTsAccessor::lt`](lt.md),
  [`DataFrameTsAccessor::le`](le.md), [`DataFrameTsAccessor::gt`](gt.md),
  [`DataFrameTsAccessor::ge`](ge.md): the other time-aligned comparisons sharing this
  same alignment model.
- [`DataFrameTsAccessor::add`](add.md): the arithmetic sibling built on the exact
  same alignment mechanism.
- [`DataFrameTsAccessor::align_to`](align_to.md): the lower-level reindex primitive
  this method's alignment step is built from.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="div.html">
    <span class="label">Previous</span>
    <span class="title">div</span>
  </a>
  <a class="next-link" href="ewm.html">
    <span class="label">Next</span>
    <span class="title">ewm</span>
  </a>
</div>


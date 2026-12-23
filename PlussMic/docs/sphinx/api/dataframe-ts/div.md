<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d76c913e16e0 -->

# DataFrameTsAccessor::div

[Back to DataFrameTsAccessor API Reference](../../dataframe_ts_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameTsAccessor::div(const DataFrame& other, TsAlignMode mode = TsAlignMode::Exact) const
```

## What It Does

Divides every bound feature by `other`, first aligning `other`'s rows onto this
accessor's own time axis according to `mode` — the exact same alignment model as
[`add()`](add.md), with division in place of addition. For each bound feature
name, `other` must have a same-named feature; that feature's values are aligned
onto this accessor's axis (producing `NULL` wherever no match is found), then
divided elementwise into the bound feature's own values.

- The result's case labels are always this accessor's own axis — see
  [`add()`](add.md) for the full notes on alignment and matching behavior, which
  apply identically here.
- Every bound feature must have a same-named counterpart on `other`, or the call
  throws.
- Division by an aligned zero follows ordinary floating-point division rules
  (producing infinity or `NaN`, displayed accordingly), not a special `NULL` case.

## Parameters

**other** (`const DataFrame&`)

The right-hand frame (the divisor). Must contain a feature with the same name as
every feature currently bound on this accessor.

**mode** (`TsAlignMode`, default `Exact`)

How `other`'s rows are matched onto this accessor's time axis — see
[`add()`](add.md) for the full description of `Exact`/`Backward`/`Forward`/`Nearest`.

## Returns

`DataFrame`
    A new frame, same shape and case labels as this accessor's bound features, with
    each feature replaced by its quotient with `other`'s aligned values.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Divide two frames whose time axes don't fully overlap, using the default `Exact` alignment.

<!-- example: table/reference/dataframe_ts/div_1.cpp -->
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
      {{"sales", Shelf(pluss::make_series({10.0, 5.0, 3.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z"})));

  auto out = left.ts().div(right);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==================
           | sales
------------------
2024-01-01 | 10   
2024-01-02 | 24   
2024-01-05 | NULL 
------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

The same two frames, using `Backward` instead of `Exact` — `2024-01-05` now picks up `right`'s most recent prior value instead of `NULL`.

<!-- example: table/reference/dataframe_ts/div_2.cpp -->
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
      {{"sales", Shelf(pluss::make_series({10.0, 5.0, 3.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z"})));
  auto out_backward = left.ts().div(right, TsAlignMode::Backward);
  std::cout << out_backward; std::cout << "\n";
  return 0;
}
```

Output

```text
==================
           | sales
------------------
2024-01-01 | 10   
2024-01-02 | 24   
2024-01-05 | 30   
------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 3

Divide by an aligned zero, and see `other` missing a same-named feature throw.

<!-- example: table/reference/dataframe_ts/div_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto left = DataFrame(
      {{"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-05T00:00:00Z"})));
  auto right_with_zero = DataFrame(
      {{"sales", Shelf(pluss::make_series({0.0, 5.0, 3.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z"})));

  auto out2 = left.ts().div(right_with_zero);
  std::cout << out2; std::cout << "\n";

  auto other_missing = DataFrame(
      {{"units", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z"})));

  try {
    auto out3 = left.ts().div(other_missing);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
==================
           | sales
------------------
2024-01-01 | inf  
2024-01-02 | 24   
2024-01-05 | NULL 
------------------
[3 cs x 1 feat]
DataFrameTsAccessor::binary: right frame is missing feature 'sales'
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_ts/div_4.cpp -->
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
      {{"sales", Shelf(pluss::make_series({10.0, 5.0, 3.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z"})));
  DataFrame bad;
  try {
    auto out = bad.ts().div(right);
  } catch (const pluss::Error& e) {
    std::cout << "div: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
div: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameTsAccessor::add`](add.md), [`DataFrameTsAccessor::sub`](sub.md),
  [`DataFrameTsAccessor::mul`](mul.md): the other elementwise arithmetic operators
  sharing this same alignment model.
- [`DataFrameTsAccessor::align_to`](align_to.md): the lower-level reindex primitive
  this method's alignment step is built from.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="diff.html">
    <span class="label">Previous</span>
    <span class="title">diff</span>
  </a>
  <a class="next-link" href="eq.html">
    <span class="label">Next</span>
    <span class="title">eq</span>
  </a>
</div>


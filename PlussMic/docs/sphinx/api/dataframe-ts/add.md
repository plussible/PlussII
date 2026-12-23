<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b47738d75683 -->

# DataFrameTsAccessor::add

[Back to DataFrameTsAccessor API Reference](../../dataframe_ts_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameTsAccessor::add(const DataFrame& other, TsAlignMode mode = TsAlignMode::Exact) const
```

## What It Does

Adds `other` to every bound feature, first aligning `other`'s rows onto this
accessor's own time axis according to `mode`. For each bound feature name, `other`
must have a same-named feature; that feature's values are aligned onto this
accessor's axis (producing `NULL` wherever no match is found), then added
elementwise to the bound feature's own values.

- The result's case labels are always this accessor's own axis — `other`'s rows
  that don't get matched (under `Exact`) or contribute (under
  `Backward`/`Forward`/`Nearest`) never introduce new rows.
- Every bound feature must have a same-named counterpart on `other`, or the call
  throws.
- `Exact` and `Backward` are shown fully worked above; `Forward`/`Nearest` follow
  the exact same asof-style matching documented on [`align_to()`](align_to.md).

## Parameters

**other** (`const DataFrame&`)

The right-hand frame. Must contain a feature with the same name as every feature
currently bound on this accessor.

**mode** (`TsAlignMode`, default `Exact`)

How `other`'s rows are matched onto this accessor's time axis:

- **`Exact`**: only rows whose axis tick matches exactly are paired; everything
  else is `NULL`.
- **`Backward`**: each row is paired with `other`'s most recent value at or before
  its own tick (a "carry the last known value forward" match).
- **`Forward`**: each row is paired with `other`'s next value at or after its own
  tick.
- **`Nearest`**: each row is paired with whichever of `other`'s values is closest in
  time, before or after.

## Returns

`DataFrame`
    A new frame, same shape and case labels as this accessor's bound features, with
    each feature replaced by its sum with `other`'s aligned values.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Add two frames whose time axes don't fully overlap, using the default `Exact` alignment.

<!-- example: table/reference/dataframe_ts/add_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto left = DataFrame(
      {{"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-05T00:00:00Z"})));
  std::cout << left; std::cout << "\n";

  auto right = DataFrame(
      {{"sales", Shelf(pluss::make_series({10.0, 5.0, 3.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z"})));
  std::cout << right; std::cout << "\n";
  auto out = left.ts().add(right);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==================
           | sales
------------------
2024-01-01 | 100  
2024-01-02 | 120  
2024-01-05 | 90   
------------------
[3 cs x 1 feat]
==================
           | sales
------------------
2024-01-01 | 10   
2024-01-02 | 5    
2024-01-03 | 3    
------------------
[3 cs x 1 feat]
==================
           | sales
------------------
2024-01-01 | 110  
2024-01-02 | 125  
2024-01-05 | NULL 
------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

The same two frames, using `Backward` instead of `Exact` — `2024-01-05` now picks up `right`'s most recent prior value instead of `NULL`.

<!-- example: table/reference/dataframe_ts/add_2.cpp -->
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
  auto out_backward = left.ts().add(right, TsAlignMode::Backward);
  std::cout << out_backward; std::cout << "\n";
  return 0;
}
```

Output

```text
==================
           | sales
------------------
2024-01-01 | 110  
2024-01-02 | 125  
2024-01-05 | 93   
------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 3

`other` is missing a same-named feature, to see the call throw.

<!-- example: table/reference/dataframe_ts/add_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto left = DataFrame(
      {{"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-05T00:00:00Z"})));
  using namespace pluss::table;

  auto other_missing = DataFrame(
      {{"units", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-03T00:00:00Z"})));

  try {
    auto out = left.ts().add(other_missing);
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

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_ts/add_4.cpp -->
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
    auto out = bad.ts().add(right);
  } catch (const pluss::Error& e) {
    std::cout << "add: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
add: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameTsAccessor::sub`](sub.md), [`DataFrameTsAccessor::mul`](mul.md),
  [`DataFrameTsAccessor::div`](div.md): the other elementwise arithmetic operators
  sharing this same alignment model.
- [`DataFrameTsAccessor::align_to`](align_to.md): the lower-level reindex primitive
  this method's alignment step is built from.

<div class="pluss-inline-prev-next">
  <a class="next-link" href="align_to.html">
    <span class="label">Next</span>
    <span class="title">align_to</span>
  </a>
</div>


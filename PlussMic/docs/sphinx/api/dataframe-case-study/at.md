<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f5d6d8112642 -->

# DataFrameCaseStudyAccessor::at

[Back to DataFrameCaseStudyAccessor API Reference](../../dataframe_case_study_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameCaseStudyAccessor::at(std::int64_t row) const
```

## What It Does

Selects exactly one case by position while preserving the result as a one-row
`DataFrame`. Nonnegative positions count from the front; negative positions count
from the end, so `-1` is the last case. The selected case label, all feature dtypes,
the frame title, and feature order survive. Unlike `slice()`, `at()` does not clamp an
out-of-range position: it fails before constructing a result.

Use `at()` when one physical row is the contract. Use `labels()` when a case-axis value
is the contract, because one label may match several rows.

- `at()` never clamps. Compare with [`slice()`](slice.md), whose bounds are always
  normalized into range instead of throwing.
- The case label at the selected position is preserved on the result, so a one-row
  frame from `at()` still reports its original case identity, not a synthetic `0`.
- `at()` is the scalar-position sibling of [`take()`](take.md) (several positions) and
  [`slice()`](slice.md) (one contiguous interval).

## Parameters

**row** (`std::int64_t`)

The case position to select. `0` is the first case; `-1` is the last. Must satisfy
`-ncases() <= row < ncases()` after normalization, or the call throws.

## Returns

`DataFrame`
    A new, one-case frame with every feature, dtype, and the selected case's label
    preserved. The source frame is unchanged.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Select the first case by a nonnegative position.

<!-- example: table/reference/dataframe_case_study/at_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({10, 7, 12}))},
  });

  auto first = frame.case_study().at(0);
  std::cout << first; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | city   units
-------------------
0    | Accra  10   
-------------------
[1 cs x 2 feat]
```
<!-- /example -->

### Example 2

A negative position counts from the end; `-1` is the last case. Chaining `features(...)` afterward projects down to a single column.

<!-- example: table/reference/dataframe_case_study/at_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({10, 7, 12}))},
  });
  auto last = frame.case_study().at(-1).features({"city"});
  std::cout << last; std::cout << "\n";
  return 0;
}
```

Output

```text
=============
     | city  
-------------
2    | Kumasi
-------------
[1 cs x 1 feat]
```
<!-- /example -->

### Example 3

An out-of-range position fails rather than clamping.

<!-- example: table/reference/dataframe_case_study/at_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({10, 7, 12}))},
  });
  try {
    (void)frame.case_study().at(3);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
DataFrame: row index out of bounds. A position counts from 0 up to the length minus 1; size() gives the length.
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_case_study/at_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({10, 7, 12}))},
  });
  DataFrame bad;
  try {
    auto first = bad.case_study().at(0);
  } catch (const pluss::Error& e) {
    std::cout << "at: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
at: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameCaseStudyAccessor::slice`](slice.md): a contiguous positional interval,
  with clamped rather than validated bounds.
- [`DataFrameCaseStudyAccessor::take`](take.md): several explicit positions, gathered
  in request order.
- [`DataFrameCaseStudyAccessor::labels`](labels.md): select by case-axis value instead
  of physical position.

<div class="pluss-inline-prev-next">
  <a class="next-link" href="labels.html"><span class="label">Next</span><span class="title">labels</span></a>
</div>


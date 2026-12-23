<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 32b1b06ab8af -->

# DataFrame::dtypes

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DTypes DataFrame::dtypes() const
```

## What It Does

Returns the concrete dtype of every feature in the frame — not just the coarse payload
family (`Series`, `Note`, `Timeline`, `TimeIndex`) but the specific scalar type
underneath, formatted as `"<Family><ConcreteType>"`, for example `Series<float64>`,
`Series<int64>`, or `Note<utf8>`. This is the schema-inspection method to reach for when
you need to know both *what kind* of column you have and *what precision or storage
type* it actually holds — before deciding whether a cast, a join, or a numeric operation
is safe.

`dtypes()` returns a `DataFrame::DTypes` object rather than a raw map or vector — an
ordered `(feature name, dtype string)` view. It supports `size()`, `empty()`,
`contains(name)`, `at(name)` / `operator[](name)`, `entries()` (the whole
`(name, dtype)` list by reference), `payloads()` (the dtype strings alone,
value-owned), range-based iteration, and its own `operator<<` for a quick printout.
`ptypes()` returns the *same* object with coarser type strings; its page carries
the [full `DTypes` member reference](ptypes.md).

- `dtypes()` reports the *concrete* dtype (`Series<float64>`, `Note<utf8>`,
  `Timeline<datetime64[ns, UTC]>`, `TimeIndex<datetime64[ns, UTC]>`). Use
  [`ptypes()`](ptypes.md) instead when you only need the coarse payload family without
  the concrete scalar type.
- `TimeIndex` is intentionally reported separately from `Timeline`: a `Timeline` stores
  temporal *values*, while a `TimeIndex` is the temporal *axis* payload used for
  time-label alignment and resampling — they are different roles even when the
  underlying concrete type looks similar.
- Iteration order matches the frame's current feature order, the same order
  [`features()`](features.md) returns.

## Parameters

`None`

## Returns

`DTypes`
    An ordered `(feature name, dtype string)` view — one entry per column, in the
    frame's feature order. Iterate it for pairs, look one up with `at("name")` /
    `operator[]`, take the whole list with `entries()`, or take just the dtype
    strings (value-owned) with `payloads()`. Full member reference on the
    [`ptypes()` page](ptypes.md).

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Inspect concrete dtypes before deciding whether to cast anything.

<!-- example: table/reference/dataframe/dtypes_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto raw = DataFrame({
      {"student_id", pluss::make_series({101.0, 102.0, 103.0})},
      {"passed",     pluss::make_series({1.0, 0.0, 1.0})},
      {"raw_name",   pluss::make_note({"Ada", "Bola", "Chen"})},
  });

  auto out = raw.dtypes();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
features  dtype
--------  --------
student_id  Series<float64>
passed  Series<float64>
raw_name  Note<utf8>
```
<!-- /example -->

### Example 2

Look up one feature's dtype directly, without iterating everything.

<!-- example: table/reference/dataframe/dtypes_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto raw = DataFrame({
      {"student_id", pluss::make_series({101.0, 102.0, 103.0})},
      {"passed",     pluss::make_series({1.0, 0.0, 1.0})},
      {"raw_name",   pluss::make_note({"Ada", "Bola", "Chen"})},
  });
  auto out = raw.dtypes();
  if (out.contains("passed")) {
    std::cout << out["passed"] << "\n";  // "Series<float64>"
  }
  return 0;
}
```

Output

```text
Series<float64>
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/dtypes_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto raw = DataFrame({
      {"student_id", pluss::make_series({101.0, 102.0, 103.0})},
      {"passed",     pluss::make_series({1.0, 0.0, 1.0})},
      {"raw_name",   pluss::make_note({"Ada", "Bola", "Chen"})},
  });
  DataFrame bad;
  try {
    auto out = bad.dtypes();
  } catch (const pluss::Error& e) {
    std::cout << "dtypes: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dtypes: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::ptypes`](ptypes.md): the coarse payload family only.
- [`DataFrame::cast`](cast.md), [`DataFrame::astype`](astype.md): change dtypes after
  inspecting them here.
- [`DataFrame::info`](info.md): dtypes alongside null counts, case range, and memory in
  one combined report.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dropposinf.html">
    <span class="label">Previous</span>
    <span class="title">dropposinf</span>
  </a>
  <a class="next-link" href="duplicated.html">
    <span class="label">Next</span>
    <span class="title">duplicated</span>
  </a>
</div>


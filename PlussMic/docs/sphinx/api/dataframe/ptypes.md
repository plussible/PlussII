<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 47c85add7b3f -->

# DataFrame::ptypes

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DTypes DataFrame::ptypes() const
```

## What It Does

Returns the coarse payload family of every feature in the frame — `Series`, `Note`,
`Timeline`, or `TimeIndex` — without the concrete scalar type underneath. Where
[`dtypes()`](dtypes.md) tells you `Series<float64>` versus `Series<int64>`,
`ptypes()` only tells you it's a `Series` at all. Reach for `ptypes()` when you're
routing logic by payload family (numeric work needs `Series`, text work needs `Note`,
and so on) and don't need the extra precision `dtypes()` provides.

Both `ptypes()` and [`dtypes()`](dtypes.md) hand back a `DataFrame::DTypes` object
rather than a raw map — an ordered feature-to-type view with lookup, iteration, a
bulk value accessor, and its own `operator<<`. Its full member surface is
[documented below](#the-dtypes-result-type); the two calls produce the same object
shape and differ only in what each type string says.

- `ptypes()` reports the *coarse* payload family only (`Series`, `Note`, `Timeline`,
  `TimeIndex`). Use [`dtypes()`](dtypes.md) when you need the concrete scalar type
  (`Series<float64>` vs `Series<int64>`) as well.
- Iteration order, `entries()`, and `payloads()` all follow the frame's current
  feature order — the same order [`features()`](features.md) returns.
- `payloads()` returns owned strings, so `const auto p = df.ptypes().payloads();`
  is safe; a reference from `at()` / `operator[]` / `entries()` is not — bind the
  `DTypes` object to a name first.

## Parameters

`None`

## Returns

`DTypes`
    An ordered `(feature name, payload family)` view — one entry per column, in the
    frame's feature order. See [The `DTypes` result type](#the-dtypes-result-type)
    for every member.

(the-dtypes-result-type)=

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Inspect payload families without the concrete scalar type.

<!-- example: table/reference/dataframe/ptypes_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto users = DataFrame({
      {"user_id",     pluss::make_series({101.0, 102.0, 103.0})},
      {"signup_note", pluss::make_note({"referral", "ad", "referral"})},
  });

  auto out = users.ptypes();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
features  dtype
--------  --------
user_id  Series
signup_note  Note
```
<!-- /example -->

### Example 2

Look up one feature's payload family directly.

<!-- example: table/reference/dataframe/ptypes_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto users = DataFrame({
      {"user_id",     pluss::make_series({101.0, 102.0, 103.0})},
      {"signup_note", pluss::make_note({"referral", "ad", "referral"})},
  });
  auto out = users.ptypes();
  if (out.contains("signup_note")) {
    std::cout << out["signup_note"] << "\n";  // "Note"
  }
  return 0;
}
```

Output

```text
Note
```
<!-- /example -->

### Example 3

Route work by payload family — iterate the pairs, keep the names you want.

<!-- example: table/reference/dataframe/ptypes_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto users = DataFrame({
      {"user_id",     pluss::make_series({101.0, 102.0, 103.0})},
      {"signup_note", pluss::make_note({"referral", "ad", "referral"})},
  });
  const auto pt = users.ptypes();

  std::vector<std::string> numeric;
  std::vector<std::string> text;
  for (const auto& [name, family] : pt) {
    if (family == "Series") numeric.push_back(name);
    else if (family == "Note") text.push_back(name);
  }

  std::cout << "numeric:";
  for (const auto& n : numeric) std::cout << " " << n;
  std::cout << "\ntext:";
  for (const auto& n : text) std::cout << " " << n;
  std::cout << "\n";
  return 0;
}
```

Output

```text
numeric: user_id
text: signup_note
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/ptypes_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto users = DataFrame({
      {"user_id",     pluss::make_series({101.0, 102.0, 103.0})},
      {"signup_note", pluss::make_note({"referral", "ad", "referral"})},
  });
  DataFrame bad;
  try {
    auto out = bad.ptypes();
  } catch (const pluss::Error& e) {
    std::cout << "ptypes: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ptypes: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::dtypes`](dtypes.md): the same `DTypes` object, with concrete type
  strings (`Series<float64>`).
- [`DataFrame::features`](features.md): the feature-name order `DTypes` follows.
- [`DataFrame::feataxis`](feataxis.md): select or route features by payload family
  in one call.
- [`DataFrame::cast`](cast.md), [`DataFrame::astype`](astype.md): change a feature's
  dtype (and, for `Timeline`/`TimeIndex`, its payload family) after inspecting it here.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="prod.html">
    <span class="label">Previous</span>
    <span class="title">prod</span>
  </a>
  <a class="next-link" href="put.html">
    <span class="label">Next</span>
    <span class="title">put</span>
  </a>
</div>


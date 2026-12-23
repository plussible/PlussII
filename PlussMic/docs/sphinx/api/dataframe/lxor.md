<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2e3426c9933f -->

# DataFrame::lxor

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::lxor(const DataFrame& other) const
DataFrame DataFrame::lxor(const Shelf& other) const
```

## What It Does

Elementwise logical XOR — the same overload shape, `Bool`-only requirement, and
positional (not case-label) matching as [`land()`](land.md). See `land()`'s "What It
Does" for the full explanation of the two overloads and the constraints on `other`.
Unlike [`land()`](land.md)/[`lor()`](lor.md), XOR reports `true` exactly where the two
operands *disagree* — a useful "exactly one of these flags is set" check.

- Requires a genuine `Bool` scalar type on every participating `Series` — see
  [`land()`](land.md)'s note on casting first with
  [`astype(..., pluss::ScalarType::Bool)`](astype.md).
- `lxor(const DataFrame&)` matches positionally by feature name and case count only —
  it does not align by case label. See [`land()`](land.md) for the full explanation.
- The reflected form [`rxor()`](rxor.md) computes the same cell values (XOR is
  commutative) and the same case labels and title too — `rxor()` and `lxor()` are
  fully interchangeable. See [`rand()`](rand.md) for the fuller explanation, including
  a note on an earlier revision where this wasn't the case.

## Parameters

**other**

`const DataFrame&` (same feature names in order, same case count, matched
positionally) or `const Shelf&` (one boolean shelf applied identically to every
feature). See [`land()`](land.md) for the full breakdown.

## Returns

`DataFrame`
    A new frame, same shape as the source, with every feature holding the logical XOR
    of the source cell and the corresponding `other` value.

## Errors

Raises `pluss::Error` when the other frame does not line up with this one (different shape or feature count); or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

XOR two boolean frames with identical feature names, case-by-case.

<!-- example: table/reference/dataframe/lxor_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto left = DataFrame({
      {"a", pluss::make_series({true, false, true}, pluss::ScalarType::Bool)},
      {"b", pluss::make_series({true, true, false}, pluss::ScalarType::Bool)},
  }, pluss::make_note({"p", "q", "r"}));

  auto right = DataFrame({
      {"a", pluss::make_series({true, true, false}, pluss::ScalarType::Bool)},
      {"b", pluss::make_series({false, true, true}, pluss::ScalarType::Bool)},
  }, pluss::make_note({"x", "y", "z"}));

  auto out = left.lxor(right);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | a      b    
-------------------
p    | false  true 
q    | true   false
r    | true   true 
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 2

XOR a frame against a single shared `Shelf`, applied identically to every feature.

<!-- example: table/reference/dataframe/lxor_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto left = DataFrame({
      {"a", pluss::make_series({true, false, true}, pluss::ScalarType::Bool)},
      {"b", pluss::make_series({true, true, false}, pluss::ScalarType::Bool)},
  }, pluss::make_note({"p", "q", "r"}));
  auto mask = Shelf(pluss::make_series({false, true, false}, pluss::ScalarType::Bool));
  auto out_shelf = left.lxor(mask);
  std::cout << out_shelf; std::cout << "\n";
  return 0;
}
```

Output

```text
==================
     | a     b    
------------------
p    | true  true 
q    | true  false
r    | true  false
------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

An error: two frames that do not line up.

<!-- example: table/reference/dataframe/lxor_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2.0, 5.0, 1.0}))},
  });
  auto other = DataFrame({
      {"id", Shelf(pluss::make_series({1.0, 2.0}))},
      {"units", Shelf(pluss::make_series({9.0, 9.0}))},
  });
  try {
    auto r = df.lxor(other);
    std::cout << "lxor: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::lxor(DataFrame): feature counts must match
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/lxor_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto left = DataFrame({
      {"a", pluss::make_series({true, false, true}, pluss::ScalarType::Bool)},
      {"b", pluss::make_series({true, true, false}, pluss::ScalarType::Bool)},
  }, pluss::make_note({"p", "q", "r"}));
  auto mask = Shelf(pluss::make_series({false, true, false}, pluss::ScalarType::Bool));
  DataFrame bad;
  try {
    auto out_shelf = bad.lxor(mask);
  } catch (const pluss::Error& e) {
    std::cout << "lxor: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lxor: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::land`](land.md): the AND counterpart, and the full explanation of this
  family's shared overload shape.
- [`DataFrame::lor`](lor.md): the OR counterpart.
- [`DataFrame::rxor`](rxor.md): the reflected form.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lt.html">
    <span class="label">Previous</span>
    <span class="title">lt</span>
  </a>
  <a class="next-link" href="map.html">
    <span class="label">Next</span>
    <span class="title">map</span>
  </a>
</div>


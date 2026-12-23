<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8be7b7abf32b -->

# DataFrame::land

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::land(const DataFrame& other) const
DataFrame DataFrame::land(const Shelf& other) const
```

## What It Does

Elementwise logical AND between every `Bool`-typed feature on this frame and the
matching value on `other`. `land()` is one of three logical methods
(`land`, [`lor()`](lor.md), [`lxor()`](lxor.md)) — each with a reflected counterpart
([`rand()`](rand.md), [`ror()`](ror.md), [`rxor()`](rxor.md)) — that operate strictly
on boolean payloads, unlike the arithmetic and comparison families.

```{important} Both operands must already be Bool Series
Every logical method requires each participating feature to be a `Series`-kind
`Shelf` with a genuine `Bool` scalar type. A numeric 0/1 column (even `int64` or
`float64`) is rejected — cast it first with
[`astype(..., pluss::ScalarType::Bool)`](astype.md) if it isn't already boolean.
```

```{important} Much simpler overload shape than add()/eq()
Unlike the arithmetic family ([`add()`](add.md)) or the comparison family
([`eq()`](eq.md)), the logical methods take no `axis` and no `AlignOptions` — there
are exactly two overloads: another `DataFrame`, or a single `Shelf`. See "Parameters"
below for what each one requires.
```

- Requires a genuine `Bool` scalar type on every participating `Series`; a numeric
  0/1 column throws rather than being treated as truthy.
- `land(const DataFrame&)` checks only that feature names match (in order) and that
  case *counts* match — it does not verify or use the case label *values* for
  alignment, unlike [`add()`](add.md)'s `AlignOptions`-based alignment.
- The reflected form [`rand()`](rand.md) computes the same cell values (AND is
  commutative) and, since a fix to an earlier revision, the same case labels and title
  too — `rand()` and `land()` are now fully interchangeable. See [`rand()`](rand.md)
  for a worked comparison and a note on the earlier behavior this replaced.

## Parameters

**other**

The right-hand operand, in one of two shapes:

- `const DataFrame&`: another frame with the **exact same feature names, in the same
  order**, and the **same number of cases**. Values are combined position-by-position
  — there is no case-label alignment step; only the feature-name list and the case
  *count* are checked, not the case label values themselves.
- `const Shelf&`: a single boolean `Shelf` whose length matches `ncases()`. The
  *same* shelf is combined against **every** feature identically, position-by-position
  — there is no per-feature broadcast the way the `Shelf` overloads of [`add()`](add.md)
  or [`eq()`](eq.md) support via `axis`.

## Returns

`DataFrame`
    A new frame, same shape as the source, with every feature holding the logical AND
    of the source cell and the corresponding `other` value.

## Errors

Raises `pluss::Error` when the other frame does not line up with this one (different shape or feature count); or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

AND two boolean frames with identical feature names, case-by-case.

<!-- example: table/reference/dataframe/land_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto left = DataFrame({
      {"a", pluss::make_series({true, false, true}, pluss::ScalarType::Bool)},
      {"b", pluss::make_series({true, true, false}, pluss::ScalarType::Bool)},
  }, pluss::make_note({"p", "q", "r"}));

  std::cout << left; std::cout << "\n";
  auto right = DataFrame({
      {"a", pluss::make_series({true, true, false}, pluss::ScalarType::Bool)},
      {"b", pluss::make_series({false, true, true}, pluss::ScalarType::Bool)},
  }, pluss::make_note({"x", "y", "z"}));

  std::cout << right; std::cout << "\n";
  auto out = left.land(right);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | a      b    
-------------------
p    | true   true 
q    | false  true 
r    | true   false
-------------------
[3 cs x 2 feat]
===================
     | a      b    
-------------------
x    | true   false
y    | true   true 
z    | false  true 
-------------------
[3 cs x 2 feat]
===================
     | a      b    
-------------------
p    | true   false
q    | false  true 
r    | false  false
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 2

AND a frame against a single shared `Shelf`, applied identically to every feature.

<!-- example: table/reference/dataframe/land_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto left = DataFrame({
      {"a", pluss::make_series({true, false, true}, pluss::ScalarType::Bool)},
      {"b", pluss::make_series({true, true, false}, pluss::ScalarType::Bool)},
  }, pluss::make_note({"p", "q", "r"}));
  auto mask = Shelf(pluss::make_series({true, false, true}, pluss::ScalarType::Bool));
  auto out_shelf = left.land(mask);
  std::cout << out_shelf; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | a      b    
-------------------
p    | true   true 
q    | false  false
r    | true   false
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

An error: two frames that do not line up.

<!-- example: table/reference/dataframe/land_3.cpp -->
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
    auto r = df.land(other);
    std::cout << "land: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::land(DataFrame): feature counts must match
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/land_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto left = DataFrame({
      {"a", pluss::make_series({true, false, true}, pluss::ScalarType::Bool)},
      {"b", pluss::make_series({true, true, false}, pluss::ScalarType::Bool)},
  }, pluss::make_note({"p", "q", "r"}));
  auto mask = Shelf(pluss::make_series({true, false, true}, pluss::ScalarType::Bool));
  DataFrame bad;
  try {
    auto out_shelf = bad.land(mask);
  } catch (const pluss::Error& e) {
    std::cout << "land: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
land: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::lor`](lor.md) / [`DataFrame::lxor`](lxor.md): the OR and XOR
  counterparts, sharing this exact overload shape.
- [`DataFrame::rand`](rand.md): the reflected form, and where the case-label caveat is
  demonstrated concretely.
- [`DataFrame::astype`](astype.md): cast a numeric feature to `Bool` before using it
  with any logical method.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="labels.html">
    <span class="label">Previous</span>
    <span class="title">labels</span>
  </a>
  <a class="next-link" href="le.html">
    <span class="label">Next</span>
    <span class="title">le</span>
  </a>
</div>


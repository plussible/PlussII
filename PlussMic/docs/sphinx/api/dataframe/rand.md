<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1f4d7a0d42ba -->

# DataFrame::rand

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::rand(const DataFrame& other) const
DataFrame DataFrame::rand(const Shelf& other) const
```

## What It Does

The reflected form of [`land()`](land.md). Since logical AND is commutative,
`frame.rand(other)` is indistinguishable from `frame.land(other)` in every observable
respect — same cell values, and (for the `DataFrame` overload) the same case labels
and title, both drawn from `frame` itself, exactly as [`land()`](land.md) documents.

```{note} Previously, the DataFrame overload inherited case labels from other
An earlier revision of `rand(const DataFrame&)` computed the reflection as
`other.land(*this)`, which meant the result's case labels and title came from
`other` instead of from the frame the method was called on — a real, verified quirk
that was documented here as a caution. That has since been fixed: `rand()` now zips
`*this` and `other` directly (with `Shelf::rand()` handling the per-cell operand
order internally), so the result's structure always comes from `*this`, matching
[`land()`](land.md) and every other method in this family. If you're working against
an older build where this fix isn't present, verify which behavior you're actually
seeing before relying on either.
```

- `rand()` and [`land()`](land.md) are fully interchangeable for `DataFrame` arguments
  — same values, same case labels, same title. The reflected name exists purely for
  symmetry with the rest of the reflected method family ([`ror()`](ror.md),
  [`rxor()`](rxor.md), [`radd()`](radd.md), and so on), not because it produces a
  different result here.
- Requires a genuine `Bool` scalar type on every participating `Series`, same as
  [`land()`](land.md).

## Parameters

**other**

`const DataFrame&` or `const Shelf&` — identical shape requirements to
[`land()`](land.md): same feature names in order and same case count for the
`DataFrame` overload; one boolean shelf matching `ncases()` for the `Shelf` overload.

## Returns

`DataFrame`
    A new frame holding the logical AND of each cell against the corresponding `other`
    value, with case labels and title drawn from the frame `rand()` was called on —
    identical in every respect to what [`land()`](land.md) would produce for the same
    arguments.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

`rand()` and `land()` produce identical results, values and case labels both.

<!-- example: table/reference/dataframe/rand_1.cpp -->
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

  auto forward = left.land(right);
  std::cout << forward; std::cout << "\n";
  auto reflected = left.rand(right);
  std::cout << reflected; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | a      b    
-------------------
p    | true   false
q    | false  true 
r    | false  false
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

The `Shelf` overload behaves identically, as it always has.

<!-- example: table/reference/dataframe/rand_2.cpp -->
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
  auto out = left.rand(mask);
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
q    | false  false
r    | true   false
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/rand_3.cpp -->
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
    auto out = bad.rand(mask);
  } catch (const pluss::Error& e) {
    std::cout << "rand: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rand: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::land`](land.md): the forward form, and the full explanation of the
  logical family's overload shape and `Bool`-only requirement.
- [`DataFrame::ror`](ror.md) / [`DataFrame::rxor`](rxor.md): the OR and XOR reflected
  forms, sharing this same now-fully-interchangeable behavior.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="radd.html">
    <span class="label">Previous</span>
    <span class="title">radd</span>
  </a>
  <a class="next-link" href="rank.html">
    <span class="label">Next</span>
    <span class="title">rank</span>
  </a>
</div>


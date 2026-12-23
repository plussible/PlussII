<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 93b1baabaed8 -->

# DataFrame::rxor

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::rxor(const DataFrame& other) const
DataFrame DataFrame::rxor(const Shelf& other) const
```

## What It Does

The reflected form of [`lxor()`](lxor.md). Since logical XOR is commutative,
`frame.rxor(other)` is indistinguishable from `frame.lxor(other)` in every observable
respect — same cell values, and (for the `DataFrame` overload) the same case labels
and title, both drawn from `frame` itself, exactly as [`lxor()`](lxor.md) documents.
See [`rand()`](rand.md) for the full explanation, including a note on a previous
revision where the `DataFrame` overload's case labels came from `other` instead —
that has since been fixed, and `rxor()` shares the fix.

- `rxor()` and [`lxor()`](lxor.md) are fully interchangeable for `DataFrame`
  arguments — same values, same case labels, same title. The reflected name exists
  purely for symmetry with the rest of the reflected method family, not because it
  produces a different result here.
- Requires a genuine `Bool` scalar type on every participating `Series`, same as
  [`land()`](land.md).

## Parameters

**other**

`const DataFrame&` or `const Shelf&` — identical shape requirements to
[`land()`](land.md).

## Returns

`DataFrame`
    A new frame holding the logical XOR of each cell against the corresponding `other`
    value, with case labels and title drawn from the frame `rxor()` was called on —
    identical in every respect to what [`lxor()`](lxor.md) would produce for the same
    arguments.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

`rxor()` and `lxor()` produce identical results, values and case labels both.

<!-- example: table/reference/dataframe/rxor_1.cpp -->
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

  auto out = left.rxor(right);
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

XOR against a single shared `Shelf`, applied identically to every feature — same result as [`left.lxor(mask)`](lxor.md).

<!-- example: table/reference/dataframe/rxor_2.cpp -->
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
  auto out_shelf = left.rxor(mask);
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

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/rxor_3.cpp -->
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
    auto out_shelf = bad.rxor(mask);
  } catch (const pluss::Error& e) {
    std::cout << "rxor: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rxor: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::lxor`](lxor.md): the forward form.
- [`DataFrame::rand`](rand.md): the fuller explanation of this reflected-family
  behavior, including a note on a previous case-label quirk that has since been fixed.
- [`DataFrame::ror`](ror.md): the OR reflected form, sharing this same behavior.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rtruediv.html">
    <span class="label">Previous</span>
    <span class="title">rtruediv</span>
  </a>
  <a class="next-link" href="sample.html">
    <span class="label">Next</span>
    <span class="title">sample</span>
  </a>
</div>


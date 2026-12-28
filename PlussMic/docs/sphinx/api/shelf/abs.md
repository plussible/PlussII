<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5ff6365b50d9 -->

# Shelf::abs

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::abs() const
```

## What It Does

Returns the elementwise absolute value of a `Series`-kind shelf — strips the sign,
leaving magnitude. Requires the shelf to be `Series`-kind.

- Requires the calling shelf to be `Series`-kind.
- A `NULL` cell on input stays `NULL` on output.

## Parameters

`None`

## Returns

`Shelf`
    A new `Series`-kind shelf, same length as `*this`, holding each element's
    absolute value.

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Absolute value strips sign; zero and positive values are unchanged.

<!-- example: table/reference/shelf/abs_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto deltas = Shelf(pluss::make_series({-2.5, 0.0, 3.5}));
  auto out = deltas.abs();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2.5
1  0
2  3.5
ptype: Series
```
<!-- /example -->

### Example 2

A non-`Series` shelf throws.

<!-- example: table/reference/shelf/abs_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto notes = Shelf(pluss::make_note({"a", "b"}));
  try {
    auto bad = notes.abs();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::abs is only valid for Series payload
```
<!-- /example -->

### Example 3

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/abs_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.abs();
    std::cout << "abs: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::abs is only valid for Series payload
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/abs_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto deltas = Shelf(pluss::make_series({-2.5, 0.0, 3.5}));
  Shelf bad;
  try {
    auto out = bad.abs();
  } catch (const pluss::Error& e) {
    std::cout << "abs: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
abs: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::clip`](clip.md): cap values into a range, rather than stripping sign.
- [`Shelf::pow`](pow.md): more general elementwise numeric transform.

<div class="pluss-inline-prev-next">
  <a class="next-link" href="acos.html">
    <span class="label">Next</span>
    <span class="title">acos</span>
  </a>
</div>


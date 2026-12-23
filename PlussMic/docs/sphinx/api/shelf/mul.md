<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a7dd4b9f15bf -->

# Shelf::mul

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::mul(double other) const
Shelf Shelf::mul(const Shelf& other) const
```

## What It Does

Elementwise multiplication, following [`add()`](add.md)'s shared mechanics. `mul()`
has its own payload special case, parallel to `add()`'s `Note`-concatenation
exception: multiplying a `Note` (string) shelf by a non-negative integral scalar
**repeats** each string that many times — `"ab".mul(3.0)` gives `"ababab"`. This only works for the scalar overload; there is no
`Note`-times-`Note` multiplication.

- See [`add()`](add.md) for the family-wide mechanics: positional matching, the
  length-mismatch throw, and how display labels carry through.
- Note repetition only exists on the scalar overload — there is no `Note`-shelf
  equivalent of `mul(const Shelf&)`; multiplying two `Note` shelves throws.
- [`rmul()`](rmul.md) produces identical results to `mul()` in every case, including
  `Note` repetition — multiplication is commutative for numbers, and the repetition
  special case doesn't check operand order at all.

## Parameters

**other** (`double` or `const Shelf&`)

The value(s) to multiply by. For a `Note` shelf, `double` must be a non-negative
integral value (`3.0`, not `3.5`).

## Returns

`Shelf`
    A new shelf holding the elementwise product — or, for a `Note` shelf multiplied
    by a scalar, each string repeated that many times.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Multiply every value by a scalar.

<!-- example: table/reference/shelf/mul_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto out = prices.mul(2.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  20
1  40
2  60
ptype: Series
```
<!-- /example -->

### Example 2

Multiply two shelves positionally.

<!-- example: table/reference/shelf/mul_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto boost = Shelf(pluss::make_series({2.0, 4.0, 5.0}));
  auto out_pair = prices.mul(boost);
  std::cout << out_pair; std::cout << "\n";
  return 0;
}
```

Output

```text
0  20
1  80
2  150
ptype: Series
```
<!-- /example -->

### Example 3

A `Note` shelf multiplied by a scalar repeats each string.

<!-- example: table/reference/shelf/mul_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto word = Shelf(pluss::make_note({"ab", "xy", "q"}));
  auto out_repeat = word.mul(3.0);
  std::cout << out_repeat; std::cout << "\n";
  return 0;
}
```

Output

```text
0  ababab
1  xyxyxy
2  qqq
ptype: Note
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/mul_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto word = Shelf(pluss::make_note({"ab", "xy", "q"}));
  Shelf bad;
  try {
    auto out_repeat = bad.mul(3.0);
  } catch (const pluss::Error& e) {
    std::cout << "mul: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
mul: Shelf::mul(double): Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::rmul`](rmul.md): the reflected form, identical in every case.
- [`Shelf::add`](add.md): the canonical reference for this family's shared
  mechanics.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mode.html">
    <span class="label">Previous</span>
    <span class="title">mode</span>
  </a>
  <a class="next-link" href="name.html">
    <span class="label">Next</span>
    <span class="title">name</span>
  </a>
</div>


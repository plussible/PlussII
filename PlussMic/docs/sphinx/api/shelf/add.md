<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 986d8d36a600 -->

# Shelf::add

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::add(double other) const
Shelf Shelf::add(const Shelf& other) const
```

## What It Does

Elementwise addition. The `double` overload adds the same scalar to every value; the
`Shelf` overload adds two shelves together **positionally** — element `i` of the
result is `(*this)[i] + other[i]` — and requires both shelves to have the same
length. There is no case-label alignment the way [`DataFrame`](../dataframe/add.md)'s
`AlignOptions` overload has; a length mismatch throws rather than padding with
`NULL`.

`add()` normally requires a numeric `Series`-backed shelf, with one special case:
two `Note` (string) shelves support `add()` too, and it means **string
concatenation**, not addition — `"north-".add("store")` behaves like `"north-" +
"store"`, not a type error.

```{important} add() is the canonical arithmetic-family reference
The rest of Shelf's arithmetic methods (`sub`, `mul`, `div`, `truediv`, `floordiv`,
`mod`, `pow`, and their reflected `r`-prefixed forms) all share this exact overload
shape, positional-matching rule, and length-mismatch behavior. Their own pages focus
on what's different about each operator; this page covers the shared mechanics once.
```

- The `Shelf` overload's error message is prefixed with the exact call site
  (`Shelf::add(Shelf)`, `Shelf::sub(Shelf)`, and so on) — every method in this
  family reports its own name, not a shared generic message.
- Mixing incompatible payload kinds (for example, adding a numeric `Series` shelf to
  a `Note` shelf) throws `"Shelf::add(Shelf): unsupported payload combination for
  operator '+' (Series vs Note)"` — `add()` only accepts two numeric shelves or two
  `Note` shelves, never a mix.
- If the calling shelf carries display/case labels (set via `label().set()`), the
  result carries those same labels forward; `other`'s labels (if any) are never
  used.
- [`radd()`](radd.md) is the reflected form — identical to `add()` for numbers
  (addition is commutative), but the operand order flips for `Note` concatenation.

## Parameters

**other** (`double` or `const Shelf&`)

The value(s) to add. For the `Shelf` overload, must be the same length as `*this`
(or a `Note`-kind shelf, for concatenation).

## Returns

`Shelf`
    A new shelf, same length as `*this`, holding the elementwise sum (or, for two
    `Note` shelves, the elementwise concatenation).

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Add a scalar to every value.

<!-- example: table/reference/shelf/add_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto out = prices.add(5.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  15
1  25
2  35
ptype: Series
```
<!-- /example -->

### Example 2

Add two shelves positionally.

<!-- example: table/reference/shelf/add_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto boost = Shelf(pluss::make_series({2.0, 4.0, 5.0}));
  auto out_pair = prices.add(boost);
  std::cout << out_pair; std::cout << "\n";
  return 0;
}
```

Output

```text
0  12
1  24
2  35
ptype: Series
```
<!-- /example -->

### Example 3

Two `Note` (string) shelves concatenate instead of erroring.

<!-- example: table/reference/shelf/add_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prefix = Shelf(pluss::make_note({"north-", "south-", "east-"}));
  auto base_name = Shelf(pluss::make_note({"store", "hub", "depot"}));
  auto out_concat = prefix.add(base_name);
  std::cout << out_concat; std::cout << "\n";
  return 0;
}
```

Output

```text
0  north-store
1  south-hub
2  east-depot
ptype: Note
```
<!-- /example -->

### Example 4

A length mismatch throws rather than aligning or padding.

<!-- example: table/reference/shelf/add_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto too_short = Shelf(pluss::make_series({1.0, 2.0}));
  try {
    auto bad = prices.add(too_short);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::add(Shelf): positional operation requires identical lengths
```
<!-- /example -->

### Example 5

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/add_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.add(1.0);
    std::cout << "add: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::add(double): unsupported payload for operator '+' (Note with scalar)
```
<!-- /example -->

### Example 6

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/add_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  Shelf bad;
  try {
    auto out = bad.add(5.0);
  } catch (const pluss::Error& e) {
    std::cout << "add: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
add: Shelf::add(double): Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::radd`](radd.md): the reflected form.
- [`Shelf::sub`](sub.md), [`Shelf::mul`](mul.md), [`Shelf::div`](div.md): the rest
  of the arithmetic family, sharing this same overload shape.
- [`DataFrame::add`](../dataframe/add.md): the multi-feature counterpart, which adds
  an `AlignOptions`-based case-label-alignment overload that `Shelf::add()` has no
  equivalent of.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="acos.html">
    <span class="label">Previous</span>
    <span class="title">acos</span>
  </a>
  <a class="next-link" href="align.html">
    <span class="label">Next</span>
    <span class="title">align</span>
  </a>
</div>


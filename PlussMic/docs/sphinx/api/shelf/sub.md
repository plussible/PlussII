<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: eb5a355f71ae -->

# Shelf::sub

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::sub(double other) const
Shelf Shelf::sub(const Shelf& other) const
```

## What It Does

Elementwise subtraction, following the same shared mechanics documented on
[`add()`](add.md): the `double` overload subtracts the same scalar from every value;
the `Shelf` overload subtracts positionally and requires matching lengths.
Subtraction is not commutative, so — unlike `add()` — `sub()` and its reflected form
[`rsub()`](rsub.md) genuinely produce different results, even for plain numbers.

Unlike `add()`, there is no `Note`-payload special case for `sub()` — subtracting one
string shelf from another always throws.

- See [`add()`](add.md) for the family-wide mechanics: positional matching, the
  length-mismatch throw (`"Shelf::sub(Shelf): positional operation requires
  identical lengths"`), and how display labels carry through.
- `sub()` has no `Note`-payload special case — subtraction between two `Note`
  shelves throws `"unsupported payload combination"`, unlike `add()`'s
  concatenation exception.

## Parameters

**other** (`double` or `const Shelf&`)

The value(s) to subtract. For the `Shelf` overload, must be the same length as
`*this`.

## Returns

`Shelf`
    A new shelf, same length as `*this`, holding the elementwise difference.

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Subtract a scalar from every value.

<!-- example: table/reference/shelf/sub_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto out = prices.sub(5.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  5
1  15
2  25
ptype: Series
```
<!-- /example -->

### Example 2

Subtract two shelves positionally.

<!-- example: table/reference/shelf/sub_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto boost = Shelf(pluss::make_series({2.0, 4.0, 5.0}));
  auto out_pair = prices.sub(boost);
  std::cout << out_pair; std::cout << "\n";
  return 0;
}
```

Output

```text
0  8
1  16
2  25
ptype: Series
```
<!-- /example -->

### Example 3

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/sub_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.sub(1.0);
    std::cout << "sub: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::sub(double): unsupported payload for operator '-' (Note with scalar)
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/sub_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  Shelf bad;
  try {
    auto out = bad.sub(5.0);
  } catch (const pluss::Error& e) {
    std::cout << "sub: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sub: Shelf::sub(double): Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::rsub`](rsub.md): the reflected form — genuinely different results here,
  unlike the commutative `add()`/`radd()` pair.
- [`Shelf::add`](add.md): the canonical reference for this family's shared
  mechanics.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="strip.html">
    <span class="label">Previous</span>
    <span class="title">strip</span>
  </a>
  <a class="next-link" href="sum.html">
    <span class="label">Next</span>
    <span class="title">sum</span>
  </a>
</div>


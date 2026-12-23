<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ec882a7cdc0d -->

# Shelf::land

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::land(const Shelf& other) const
```

## What It Does

Elementwise logical AND. Unlike the arithmetic and comparison families, `land()` has
only one overload — there's no scalar form, since a scalar boolean would just be
`true`/`false` applied uniformly, which reads more clearly as a plain `if`. Both
`*this` and `other` must be genuine `Bool`-typed `Series` shelves (not `0`/`1`
numbers — cast first with `astype(pluss::ScalarType::Bool)` if needed), and must be
the same length; matching is purely positional.

```{important} land() is the canonical logical-family reference
`lor` and `lxor` share this exact single-overload shape, `Bool`-only requirement,
and positional matching. Their own pages focus on what's different about each
operator. See [`rand()`](rand.md) for an important difference in how display labels
carry through the reflected forms of this family — genuinely different from the rest
of this reference's reflected-method pairs.
```

- Matching is purely positional, the same as the arithmetic and comparison
  families — there is no case-label alignment.
- The result's display labels always come from `*this` (the object `land()` was
  called on), never from `other`.

## Parameters

**other** (`const Shelf&`)

A `Bool`-typed `Series` shelf, the same length as `*this`.

## Returns

`Shelf`
    A new `Bool`-typed shelf, same length as `*this`, holding the elementwise
    logical AND. Display labels (if `*this` has any set via `label().set()`) carry
    through onto the result.

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

AND two boolean shelves, with display labels set on both sides.

<!-- example: table/reference/shelf/land_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto left = Shelf(pluss::make_series({true, false, true}, pluss::ScalarType::Bool))
                  .label().set(Shelf(pluss::make_note({"p", "q", "r"})));
  auto right = Shelf(pluss::make_series({true, true, false}, pluss::ScalarType::Bool))
                   .label().set(Shelf(pluss::make_note({"x", "y", "z"})));

  auto out = left.land(right);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
p  true
q  false
r  false
ptype: Series
```
<!-- /example -->

### Example 2

A non-`Bool` operand throws.

<!-- example: table/reference/shelf/land_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto left = Shelf(pluss::make_series({true, false, true}, pluss::ScalarType::Bool))
                  .label().set(Shelf(pluss::make_note({"p", "q", "r"})));
  auto numeric = Shelf(pluss::make_series({1.0, 0.0, 1.0}));
  try {
    auto bad = left.land(numeric);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::land(Shelf): operation requires a Bool Series payload
```
<!-- /example -->

### Example 3

A length mismatch throws too.

<!-- example: table/reference/shelf/land_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto left = Shelf(pluss::make_series({true, false, true}, pluss::ScalarType::Bool))
                  .label().set(Shelf(pluss::make_note({"p", "q", "r"})));
  auto too_short = Shelf(pluss::make_series({true, false}, pluss::ScalarType::Bool));
  try {
    auto bad = left.land(too_short);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::land(Shelf): positional logical operation requires identical lengths
```
<!-- /example -->

### Example 4

The same call with the operands swapped in role (`a` and `b` exchange places).

<!-- example: table/reference/shelf/land_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto a = Shelf(pluss::make_series(std::vector<bool>{true, true, false, false}));
  auto b = Shelf(pluss::make_series(std::vector<bool>{true, false, true, false}));
  std::cout << a.land(b) << "\n";
  std::cout << b.land(a) << "\n";
  return 0;
}
```

Output

```text
0  true
1  false
2  false
3  false
ptype: Series

0  true
1  false
2  false
3  false
ptype: Series
```
<!-- /example -->

### Example 5

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/land_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = s.land(s);
    std::cout << "land: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::land(Shelf): operation requires a Bool Series payload
```
<!-- /example -->

### Example 6

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/land_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto a = Shelf(pluss::make_series(std::vector<bool>{true, true, false, false}));
  auto b = Shelf(pluss::make_series(std::vector<bool>{true, false, true, false}));
  Shelf bad;
  try {
    std::cout << bad.land(b) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "land: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
land: Shelf::land(Shelf): operand is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::rand`](rand.md): the reflected form — same values, but a genuinely
  different label-carry rule.
- [`Shelf::lor`](lor.md), [`Shelf::lxor`](lxor.md): the rest of the logical
  family, sharing this exact shape.
- [`DataFrame::land`](../dataframe/land.md): the multi-feature counterpart.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="label.html">
    <span class="label">Previous</span>
    <span class="title">label</span>
  </a>
  <a class="next-link" href="le.html">
    <span class="label">Next</span>
    <span class="title">le</span>
  </a>
</div>


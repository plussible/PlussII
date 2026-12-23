<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8ed5151e150e -->

# Shelf::radd

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::radd(double other) const
Shelf Shelf::radd(const Shelf& other) const
```

## What It Does

The reflected form of [`add()`](add.md). For numbers, addition is commutative, so
`radd()` and `add()` produce identical results in every observable way. The
distinction only matters for `Note` (string) shelves, where `add()` means
concatenation and concatenation order depends on which operand comes first —
`radd()` reverses that order.

- For numeric shelves, `radd()` exists purely for API symmetry with the rest of the
  reflected family (`rsub`, `rmul`, and so on) — there is no behavioral reason to
  prefer it over `add()`.
- See [`add()`](add.md) for the shared mechanics every arithmetic method in this
  family follows: positional matching, the length-mismatch throw, and the
  `Note`-concatenation special case.

## Parameters

**other** (`double` or `const Shelf&`)

Same shape as [`add()`](add.md).

## Returns

`Shelf`
    For numbers, identical to what `add()` would produce for the same arguments. For
    two `Note` shelves, the concatenation with the operand order reversed.

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

For a scalar, `radd()` and `add()` agree exactly.

<!-- example: table/reference/shelf/radd_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto out = prices.radd(5.0);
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

For `Note` shelves, `radd()` concatenates in the opposite order from `add()`.

<!-- example: table/reference/shelf/radd_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prefix = Shelf(pluss::make_note({"north-", "south-", "east-"}));
  auto base_name = Shelf(pluss::make_note({"store", "hub", "depot"}));

  auto forward = prefix.add(base_name);
  auto reflected = prefix.radd(base_name);
  std::cout << forward << "\n" << reflected;
  return 0;
}
```

Output

```text
0  north-store
1  south-hub
2  east-depot
ptype: Note

0  storenorth-
1  hubsouth-
2  depoteast-
ptype: Note
```
<!-- /example -->

### Example 3

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/radd_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.radd(1.0);
    std::cout << "radd: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::radd(double): unsupported payload for operator '+' (Note with scalar)
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/radd_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  Shelf bad;
  try {
    auto out = bad.radd(5.0);
  } catch (const pluss::Error& e) {
    std::cout << "radd: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
radd: Shelf::radd(double): Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::add`](add.md): the forward form, and the canonical reference for this
  whole arithmetic family's shared mechanics.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="put.html">
    <span class="label">Previous</span>
    <span class="title">put</span>
  </a>
  <a class="next-link" href="rand.html">
    <span class="label">Next</span>
    <span class="title">rand</span>
  </a>
</div>


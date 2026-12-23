<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 99bedd0e0188 -->

# Shelf::rmul

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::rmul(double other) const
Shelf Shelf::rmul(const Shelf& other) const
```

## What It Does

The reflected form of [`mul()`](mul.md). Multiplication is commutative, so `rmul()`
and `mul()` always agree — including for `Note`-shelf repetition, since the
repetition special case never inspects operand order.

- `rmul()` exists purely for API symmetry with the rest of the reflected family —
  there is no case where it behaves differently from `mul()`.

## Parameters

**other** (`double` or `const Shelf&`)

Same shape as [`mul()`](mul.md).

## Returns

`Shelf`
    Identical to what `mul()` would produce for the same arguments.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

`rmul()` and `mul()` agree, for numbers and for `Note` repetition alike.

<!-- example: table/reference/shelf/rmul_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto word = Shelf(pluss::make_note({"ab", "xy", "q"}));

  std::cout << prices.rmul(2.0) << "\n" << word.rmul(3.0);
  return 0;
}
```

Output

```text
0  20
1  40
2  60
ptype: Series

0  ababab
1  xyxyxy
2  qqq
ptype: Note
```
<!-- /example -->

### Example 2

Two scalars on the left.

<!-- example: table/reference/shelf/rmul_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({4.0, 1.0, 3.0}));
  std::cout << s << "\n";
  std::cout << s.rmul(10.0) << "\n";
  std::cout << s.rmul(-1.0) << "\n";
  return 0;
}
```

Output

```text
0  4
1  1
2  3
ptype: Series

0  40
1  10
2  30
ptype: Series

0  -4
1  -1
2  -3
ptype: Series
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/rmul_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({4.0, 1.0, 3.0}));
  Shelf bad;
  try {
    std::cout << bad.rmul(10.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rmul: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rmul: Shelf::rmul(double): Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::mul`](mul.md): the forward form, and the full documentation of the
  `Note`-repetition special case.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rmod.html">
    <span class="label">Previous</span>
    <span class="title">rmod</span>
  </a>
  <a class="next-link" href="ror.html">
    <span class="label">Next</span>
    <span class="title">ror</span>
  </a>
</div>


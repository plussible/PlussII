<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 07fbc9f2ee8f -->

# Shelf::ror

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::ror(const Shelf& other) const
```

## What It Does

The reflected form of [`lor()`](lor.md). Logical OR is commutative, so `ror()` and
`lor()` always compute the same boolean values — but, exactly like
[`rand()`](rand.md) versus [`land()`](land.md), `ror()`'s result carries display
labels from `other` instead of from `*this`. See [`rand()`](rand.md) for the full
explanation and a worked example of this label-carry difference.

- See [`rand()`](rand.md) for the full explanation of this label-carry difference,
  which applies identically here.

## Parameters

**other** (`const Shelf&`)

Same shape as [`lor()`](lor.md).

## Returns

`Shelf`
    The same values [`lor()`](lor.md) would produce for the same arguments, with
    display labels carried from `other` instead of `*this`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Same values as `lor()`.

<!-- example: table/reference/shelf/ror_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto left = Shelf(pluss::make_series({true, false, false}, pluss::ScalarType::Bool));
  auto right = Shelf(pluss::make_series({false, false, true}, pluss::ScalarType::Bool));

  auto out = left.ror(right);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  true
1  false
2  true
ptype: Series
```
<!-- /example -->

### Example 2

The same call with the operands swapped in role (`a` and `b` exchange places).

<!-- example: table/reference/shelf/ror_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto a = Shelf(pluss::make_series(std::vector<bool>{true, true, false, false}));
  auto b = Shelf(pluss::make_series(std::vector<bool>{true, false, true, false}));
  std::cout << a.ror(b) << "\n";
  std::cout << b.ror(a) << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  true
3  false
ptype: Series

0  true
1  true
2  true
3  false
ptype: Series
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/ror_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto a = Shelf(pluss::make_series(std::vector<bool>{true, true, false, false}));
  auto b = Shelf(pluss::make_series(std::vector<bool>{true, false, true, false}));
  Shelf bad;
  try {
    std::cout << bad.ror(b) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ror: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ror: Shelf::ror(Shelf): operand is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::lor`](lor.md): the forward form.
- [`Shelf::rand`](rand.md): the fuller explanation of this reflected-family
  label-carry behavior.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rmul.html">
    <span class="label">Previous</span>
    <span class="title">rmul</span>
  </a>
  <a class="next-link" href="round.html">
    <span class="label">Next</span>
    <span class="title">round</span>
  </a>
</div>


<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 741ed26ba5d3 -->

# Shelf::rxor

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::rxor(const Shelf& other) const
```

## What It Does

The reflected form of [`lxor()`](lxor.md). Logical XOR is commutative, so `rxor()`
and `lxor()` always compute the same boolean values — but, exactly like
[`rand()`](rand.md) versus [`land()`](land.md), `rxor()`'s result carries display
labels from `other` instead of from `*this`. See [`rand()`](rand.md) for the full
explanation and a worked example of this label-carry difference.

- See [`rand()`](rand.md) for the full explanation of this label-carry difference,
  which applies identically here.

## Parameters

**other** (`const Shelf&`)

Same shape as [`lxor()`](lxor.md).

## Returns

`Shelf`
    The same values [`lxor()`](lxor.md) would produce for the same arguments, with
    display labels carried from `other` instead of `*this`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Same values as `lxor()`.

<!-- example: table/reference/shelf/rxor_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto left = Shelf(pluss::make_series({true, false, true}, pluss::ScalarType::Bool));
  auto right = Shelf(pluss::make_series({true, true, false}, pluss::ScalarType::Bool));

  auto out = left.rxor(right);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  true
ptype: Series
```
<!-- /example -->

### Example 2

The same call with the operands swapped in role (`a` and `b` exchange places).

<!-- example: table/reference/shelf/rxor_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto a = Shelf(pluss::make_series(std::vector<bool>{true, true, false, false}));
  auto b = Shelf(pluss::make_series(std::vector<bool>{true, false, true, false}));
  std::cout << a.rxor(b) << "\n";
  std::cout << b.rxor(a) << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  true
3  false
ptype: Series

0  false
1  true
2  true
3  false
ptype: Series
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/rxor_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto a = Shelf(pluss::make_series(std::vector<bool>{true, true, false, false}));
  auto b = Shelf(pluss::make_series(std::vector<bool>{true, false, true, false}));
  Shelf bad;
  try {
    std::cout << bad.rxor(b) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rxor: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rxor: Shelf::rxor(Shelf): operand is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::lxor`](lxor.md): the forward form.
- [`Shelf::rand`](rand.md): the fuller explanation of this reflected-family
  label-carry behavior.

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


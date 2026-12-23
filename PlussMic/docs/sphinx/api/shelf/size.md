<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1ce95b95829f -->

# Shelf::size

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
std::int64_t Shelf::size() const
```

## What It Does

Returns the number of elements (rows) in the shelf — the one dimension a `Shelf`
has, regardless of payload kind. This is the same count [`shape()`](shape.md) reports
as its first element and [`ncases()`](ncases.md) returns under a different name.

- Counts every element, valid or `NULL` — see [`count()`](count.md) for a
  non-null-only count.
- Calling `size()` on an undefined shelf throws `"Shelf: undefined handle"` — see
  [`defined()`](defined.md).

## Parameters

`None`

## Returns

`std::int64_t`
    The element count. `0` for an empty (but still defined) shelf.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A shelf's size is independent of payload kind.

<!-- example: table/reference/shelf/size_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto numbers = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto words = Shelf(pluss::make_note({"a", "b"}));
  std::cout << numbers.size() << "\n";
  std::cout << words.size();
  return 0;
}
```

Output

```text
3
2
```
<!-- /example -->

### Example 2

`size()` counts every element, including `NULL` ones — it's not a non-null count.

<!-- example: table/reference/shelf/size_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_nulls = Shelf(pluss::make_series({1.0, 2.0, 3.0}),
      pluss::make_series(std::vector<bool>{true, false, true}));
  std::cout << with_nulls.size();
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/size_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_nulls = Shelf(pluss::make_series({1.0, 2.0, 3.0}),
      pluss::make_series(std::vector<bool>{true, false, true}));
  Shelf bad;
  try {
    std::cout << bad.size();
  } catch (const pluss::Error& e) {
    std::cout << "size: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
size: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::ncases`](ncases.md): the same count, under DataFrame-consistent naming.
- [`Shelf::shape`](shape.md): `{size(), 1}` — the shelf's shape as a pair.
- [`Shelf::count`](count.md): the non-null element count.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="shuffle.html">
    <span class="label">Previous</span>
    <span class="title">shuffle</span>
  </a>
  <a class="next-link" href="skew.html">
    <span class="label">Next</span>
    <span class="title">skew</span>
  </a>
</div>


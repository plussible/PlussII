<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6af5646f5d13 -->

# Shelf::ncases

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
std::int64_t Shelf::ncases() const
```

## What It Does

An exact alias for [`size()`](size.md) — returns the same element count, under the
"cases" terminology used consistently across `DataFrame::ncases()`. There is no
behavioral difference between the two; `ncases()` exists purely so code working with
both `Shelf` and `DataFrame` can use the same method name for "how many rows."

- Literally `return size();` internally — no separate logic.
- Exists for naming symmetry with `DataFrame::ncases()`.

## Parameters

`None`

## Returns

`std::int64_t`
    The element count — identical to `size()`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

`ncases()` and `size()` always agree.

<!-- example: table/reference/shelf/ncases_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  std::cout << scores.ncases() << " " << scores.size();
  return 0;
}
```

Output

```text
4 4
```
<!-- /example -->

### Example 2

An empty slice has no cases.

<!-- example: table/reference/shelf/ncases_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({4.0, 1.0, 3.0}));
  std::cout << s << "\n";
  std::cout << s.slice(0, 0).ncases() << "\n";
  return 0;
}
```

Output

```text
0  4
1  1
2  3
ptype: Series

0
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/ncases_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  Shelf bad;
  try {
    std::cout << bad.ncases() << " " << scores.size();
  } catch (const pluss::Error& e) {
    std::cout << "ncases: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ncases: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::size`](size.md): the method `ncases()` delegates to.
- [`Shelf::shape`](shape.md): the pair form, `{ncases(), 1}`.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="named.html">
    <span class="label">Previous</span>
    <span class="title">named</span>
  </a>
  <a class="next-link" href="ndistinct.html">
    <span class="label">Next</span>
    <span class="title">ndistinct</span>
  </a>
</div>


<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 65c4f9a3c0cc -->

# Shelf::ndistinct

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
ShelfValue Shelf::ndistinct(bool dropnull = true) const
```

## What It Does

Returns the number of distinct values in the shelf, as a scalar
`ShelfValue`. This is exactly `distinct(dropnull).size()` wrapped as a scalar
— the same grouping rule (each value's string form) and the same `dropnull`
convention as [`distinct()`](distinct.md) apply here; only the return shape
differs (a count instead of the values themselves).

See [`Shelf::sum`'s note on printing a `ShelfValue`](sum.md) — streaming the
result directly (`std::cout << out`) prints its full diagnostic form, not a
bare number; both examples below use `.to_int()` for a clean integer instead.

- Equivalent to `distinct(dropnull).size()`; the same first-seen grouping rule
  applies, though `ndistinct()` doesn't preserve or expose the order.
- With `dropnull = false`, any number of missing entries contributes at most
  `1` to the total, never one per occurrence.

## Parameters

**dropnull** (`bool`, default `true`)

- `true` (the default): missing entries don't count toward the distinct
  total.
- `false`: a missing entry counts as one additional distinct "value" (all
  missing entries collapse into that single extra count, they don't count
  individually).

## Returns

`ShelfValue`
    A scalar `Int64` holding the distinct-value count.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Count distinct values.

<!-- example: table/reference/shelf/ndistinct_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Kumasi"}));
  auto out = cities.ndistinct();
  std::cout << out.to_int();
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 2

`dropnull = false` adds one to the count if any entry is missing — regardless of how many are missing.

<!-- example: table/reference/shelf/ndistinct_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gaps = Shelf(
      pluss::make_note({"Accra", "", "Tema", ""}),
      pluss::make_series(std::vector<bool>{true, false, true, false})
  );
  auto out2 = with_gaps.ndistinct(false);
  std::cout << out2.to_int();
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

<!-- example: table/reference/shelf/ndistinct_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Kumasi"}));
  Shelf bad;
  try {
    auto out = bad.ndistinct();
  } catch (const pluss::Error& e) {
    std::cout << "ndistinct: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ndistinct: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::distinct`](distinct.md): the distinct values themselves, in
  first-seen order.
- [`Shelf::freq`](freq.md): a full per-value frequency breakdown instead of
  a single count.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ncases.html">
    <span class="label">Previous</span>
    <span class="title">ncases</span>
  </a>
  <a class="next-link" href="ne.html">
    <span class="label">Next</span>
    <span class="title">ne</span>
  </a>
</div>


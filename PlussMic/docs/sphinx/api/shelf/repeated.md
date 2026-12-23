<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 939a8e4d6885 -->

# Shelf::repeated

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::repeated() const
```

## What It Does

Returns a boolean shelf, the same length as the source, marking **every**
entry whose value occurs more than once — including the occurrence that
[`duplicated()`](duplicated.md) would leave unmarked as the "survivor." Where
`duplicated()` answers "which entries are extra copies to drop," `repeated()`
answers "which entries belong to a repeated group at all." For values `[A, B,
A, C, B]`, `repeated()` marks `[true, true, true, false, true]` — both `A`s and
both `B`s are `true`, `C` (unique) is `false` — whereas `duplicated()` with the
default policy would mark only the second `A` and second `B`
(`[false, false, true, false, true]`).

- Grouping is by each value's string form, matching
  [`distinct()`](distinct.md)/[`duplicated()`](duplicated.md)/[`freq()`](freq.md);
  works across every payload kind.
- Marks the whole repeated group, unlike `duplicated()`, which leaves one
  designated survivor per group unmarked.

## Parameters

`None`

## Returns

`Shelf`
    A boolean `Series`, same length as the source, `true` at every position
    whose value occurs more than once anywhere in the shelf.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Mark every member of a repeated value's group.

<!-- example: table/reference/shelf/repeated_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Kumasi", "Tema"}));
  auto out = cities.repeated();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  true
3  false
4  true
ptype: Series
```
<!-- /example -->

### Example 2

A shelf without repeated values.

<!-- example: table/reference/shelf/repeated_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  std::cout << s.repeated() << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  false
ptype: Series
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/repeated_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  Shelf bad;
  try {
    std::cout << bad.repeated() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "repeated: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
repeated: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::duplicated`](duplicated.md): mark only the *extra* occurrences
  under a keep-first/keep-last policy, leaving one survivor per group unmarked.
- [`Shelf::distinct`](distinct.md): the deduplicated values themselves.
- [`Shelf::filter`](filter.md): apply the mask this method returns to
  actually select the repeated rows.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rdiv.html">
    <span class="label">Previous</span>
    <span class="title">rdiv</span>
  </a>
  <a class="next-link" href="replace.html">
    <span class="label">Next</span>
    <span class="title">replace</span>
  </a>
</div>


<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3639db85e620 -->

# Shelf::distinct

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::distinct(bool dropnull = true) const
```

## What It Does

Returns the distinct values of the shelf, one representative per value, in
**first-seen order** — not sorted. Grouping is done by each value's string form
(the same conversion [`freq()`](freq.md) uses), so this works on any payload
kind, not just `Note`. Unlike a sort-based dedup, the surviving representative
for each value is always the earliest occurrence, and the relative order of
distinct values in the output matches the order they first appeared in the
source shelf.

- Order is first-seen, never sorted — see [`arrange()`](arrange.md) if
  you want the distinct values in value order instead.
- `dropnull = false` keeps at most one missing entry, not one per occurrence.
- Grouping is by each value's string form, so this works across every payload
  kind.

## Parameters

**dropnull** (`bool`, default `true`)

- `true` (the default): missing entries are excluded entirely from the
  result.
- `false`: at most one missing entry is kept, appearing at the position of
  its first occurrence among the survivors.

## Returns

`Shelf`
    A new shelf holding one representative of each distinct value, in
    first-seen order. Shorter than (or equal in length to) the source shelf.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Collect distinct values in first-seen order.

<!-- example: table/reference/shelf/distinct_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Kumasi"}));
  auto out = cities.distinct();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  Accra
1  Tema
2  Kumasi
ptype: Note
```
<!-- /example -->

### Example 2

`dropnull = false` keeps a single representative missing entry.

<!-- example: table/reference/shelf/distinct_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_note({"Accra", "", "Tema", ""}),
      pluss::make_series(std::vector<bool>{true, false, true, false})
  );
  auto out2 = with_gap.distinct(false);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  Accra
1  NULL
2  Tema
ptype: Note
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/distinct_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Kumasi"}));
  Shelf bad;
  try {
    auto out = bad.distinct();
  } catch (const pluss::Error& e) {
    std::cout << "distinct: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
distinct: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::ndistinct`](ndistinct.md): the count of distinct values, without
  the values themselves.
- [`Shelf::freq`](freq.md): distinct values paired with their occurrence
  counts, sorted by frequency instead of first-seen order.
- [`Shelf::duplicated`](duplicated.md) / [`Shelf::repeated`](repeated.md):
  boolean masks over the original shelf's positions, rather than a
  deduplicated shelf.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="describe.html">
    <span class="label">Previous</span>
    <span class="title">describe</span>
  </a>
  <a class="next-link" href="div.html">
    <span class="label">Next</span>
    <span class="title">div</span>
  </a>
</div>


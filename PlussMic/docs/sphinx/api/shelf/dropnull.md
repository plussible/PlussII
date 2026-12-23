<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f340c7779452 -->

# Shelf::dropnull

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::dropnull() const
```

## What It Does

Returns a new, compacted shelf containing only the entries **not** marked missing
by the validity mask. If the shelf carries no validity mask at all, this is a
no-op — the shelf is returned unchanged (there's nothing to drop). Otherwise, it
gathers the indices of every valid entry and calls [`take()`](take.md) with them,
so the result is a genuinely shorter shelf (no null holes left in place) rather
than the original length with gaps. The result never carries a leftover validity
mask, even if `take()`'s bookkeeping would otherwise attach one — `dropnull()`
explicitly clears it, so a fully-valid result reports no mask at all.

```{note} mask-driven, not NaN-driven
`dropnull()` inspects the shelf's validity mask only. A plain `NaN` inside a
numeric `Series` is not, by itself, "missing" to `dropnull()` unless that position
is also marked invalid in the mask — see [`isnull()`](isnull.md) for the same
mask-vs-`NaN` distinction.
```

- `dropnull` removes missing cells only; a `NaN` or an infinity is a value and stays. Use [`dropnan`](dropnan.md), [`dropinf`](dropinf.md) or [`dropinvalid`](dropinvalid.md) for those. See [Missing, NaN and infinity](../../guide/missing_nan_and_inf.md).
- No-op when there's no validity mask — returns the shelf unchanged, not a copy
  with a fresh empty mask.
- The result is compacted: surviving entries are re-indexed, never left with holes
  at their old positions.
- The result never carries a leftover validity mask, even when every surviving
  entry happens to be valid.
- Driven entirely by the validity mask, not by `NaN`/sentinel values inside the
  payload — see the note above.

## Parameters

`None`

## Returns

`Shelf`
    A new shelf holding only the valid entries, compacted (re-indexed from `0`),
    with no validity mask attached.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Drop the entries marked missing.

<!-- example: table/reference/shelf/dropnull_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(
      pluss::make_series({10.0, 20.0, 30.0, 40.0}),
      pluss::make_series(std::vector<bool>{true, false, true, false})
  );
  auto out = values.dropnull();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  10
1  30
ptype: Series
```
<!-- /example -->

### Example 2

No validity mask at all is a no-op — the shelf comes back unchanged.

<!-- example: table/reference/shelf/dropnull_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto plain = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto out2 = plain.dropnull();
  std::cout << out2.size();
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 3

Every entry marked invalid drops the whole shelf to empty.

<!-- example: table/reference/shelf/dropnull_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto all_missing = Shelf(
      pluss::make_series({1.0, 2.0, 3.0}),
      pluss::make_series(std::vector<bool>{false, false, false})
  );
  auto out3 = all_missing.dropnull();
  std::cout << out3; std::cout << "\n";
  return 0;
}
```

Output

```text
ptype: Series
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/dropnull_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto plain = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  Shelf bad;
  try {
    auto out2 = bad.dropnull();
  } catch (const pluss::Error& e) {
    std::cout << "dropnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dropnull: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::isnull`](isnull.md) / [`Shelf::notnull`](notnull.md): inspect the
  mask without dropping anything.
- [`Shelf::fillnull`](fillnull.md): replace missing entries instead of removing
  them.
- [`Shelf::take`](take.md): the underlying selection mechanism this method uses.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dropneginf.html">
    <span class="label">Previous</span>
    <span class="title">dropneginf</span>
  </a>
  <a class="next-link" href="dropposinf.html">
    <span class="label">Next</span>
    <span class="title">dropposinf</span>
  </a>
</div>


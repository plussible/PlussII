<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 54721de24d22 -->

# Shelf::csmin

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
ShelfValue Shelf::csmin() const
```

## What It Does

Returns the **case label** of the row holding the smallest value in the shelf
— not the value itself. `"cs"` stands for case: this is the "which row" answer
(like `idxmin` elsewhere), scanning every valid entry, comparing by the same
rule [`arrange()`](arrange.md) uses, and returning
[`caselbl()`](label.md) at the winning row's position. If the shelf has no
explicit case labels, that's the default `0`-based position; if it does (via
[`label().set(...)`](label.md) or the `caselbl()` mutator), it's that label's
own value.

Ties keep the **first** occurrence — if two rows tie for the smallest value,
the earlier row's label is returned, not the later one. Works on every payload
kind (comparison is delegated to the same generic row-comparison logic
`arrange()` uses). Missing entries are skipped when scanning; an empty
shelf, or one where every entry is missing, throws.

See [`Shelf::sum`'s note on printing a `ShelfValue`](sum.md) — the examples
below use `.to_int()` (default integer labels) or `.to_str()` (explicit `Note`
labels) instead of streaming the `ShelfValue` directly.

- Returns the **case label**, not the value — pair with [`min()`](min.md) if
  you want the value itself.
- Ties keep the first occurrence.
- Works on every payload kind, since row comparison is delegated to the same
  logic [`arrange()`](arrange.md) uses.
- An empty shelf throws `"Shelf::csmin on an empty Shelf"`; a shelf with no
  observed values throws `"Shelf::csmin on an all-null Shelf"`.

## Parameters

`None`

## Returns

`ShelfValue`
    A scalar holding the case label of the minimum-valued row — an `Int64`
    position by default, or whatever payload kind the shelf's own case labels
    use if explicit labels are set.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Without explicit case labels, `csmin()` returns the `0`-based position of the smallest value.

<!-- example: table/reference/shelf/csmin_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({30.0, 10.0, 50.0, 20.0, 40.0}));
  auto out = scores.csmin();
  std::cout << out.to_int();
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 2

With explicit `Note` case labels attached, `csmin()` returns that row's actual label text.

<!-- example: table/reference/shelf/csmin_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({30.0, 10.0, 50.0, 20.0, 40.0}));
  auto labeled = scores.label().set(Shelf(pluss::make_note({"Ada", "Bo", "Cy", "Dee", "Evan"})));
  auto out2 = labeled.csmin();
  std::cout << out2.to_str();
  return 0;
}
```

Output

```text
Bo
```
<!-- /example -->

### Example 3

Ties keep the first occurrence.

<!-- example: table/reference/shelf/csmin_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tied = Shelf(pluss::make_series({10.0, 10.0, 30.0}));
  auto out3 = tied.csmin();
  std::cout << out3.to_int();
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 4

Missing entries are skipped when scanning, regardless of their underlying stored value.

<!-- example: table/reference/shelf/csmin_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_series({5.0, 1.0, 8.0}),
      pluss::make_series(std::vector<bool>{true, false, true})
  );
  auto out4 = with_gap.csmin();
  std::cout << out4.to_int();
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 5

An empty or entirely-missing shelf throws.

<!-- example: table/reference/shelf/csmin_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto all_missing = Shelf(
      pluss::make_series({1.0, 2.0}),
      pluss::make_series(std::vector<bool>{false, false})
  );
  try {
    auto bad = all_missing.csmin();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::csmin on an all-null Shelf
```
<!-- /example -->

### Example 6

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/csmin_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tied = Shelf(pluss::make_series({10.0, 10.0, 30.0}));
  Shelf bad;
  try {
    auto out3 = bad.csmin();
  } catch (const pluss::Error& e) {
    std::cout << "csmin: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
csmin: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::csmax`](csmax.md): the case label of the largest-valued row.
- [`Shelf::min`](min.md): the minimum value itself, rather than its row's
  label.
- [`Shelf::label`](label.md): the full case-label accessor this method reads
  from.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="csmax.html">
    <span class="label">Previous</span>
    <span class="title">csmax</span>
  </a>
  <a class="next-link" href="cummax.html">
    <span class="label">Next</span>
    <span class="title">cummax</span>
  </a>
</div>


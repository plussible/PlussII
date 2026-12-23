<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c932069d74cd -->

# Shelf::duplicated

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::duplicated(bool keep_first = true, bool keep_last = false) const
```

## What It Does

Returns a boolean shelf, the same length as the source, marking which entries
are duplicate *followers* of an earlier (or later) occurrence — one designated
occurrence per distinct value is left `false` (the "survivor"), and every other
occurrence of that value is marked `true`. Which occurrence survives is
controlled by `keep_first`/`keep_last`:

- `keep_first = true` (the default): the *first* occurrence of each value is
  the survivor; every later repeat is marked `true`.
- `keep_last = true`: the *last* occurrence is the survivor instead; every
  earlier repeat is marked `true`.

`keep_first` and `keep_last` cannot both be `true` — that throws. A value that
appears only once is never marked, regardless of the policy. This method only
*reports* duplicate membership — it never removes or reorders anything itself;
pass the result to [`filter()`](filter.md) to actually drop the flagged rows.

- Grouping is by each value's string form, matching
  [`distinct()`](distinct.md)/[`freq()`](freq.md); works across every payload
  kind.
- A value occurring only once is never flagged, under either policy.
- Reports membership only — combine with [`filter()`](filter.md) (or its
  logical negation) to actually drop or keep duplicates.
- `keep_first && keep_last` throws `"Shelf::duplicated: keep_first and
  keep_last cannot both be true"`.

## Parameters

**keep_first** (`bool`, default `true`)

Treat each value's first occurrence as the survivor (left `false`).

**keep_last** (`bool`, default `false`)

Treat each value's last occurrence as the survivor (left `false`) instead.
Cannot be `true` at the same time as `keep_first`.

## Returns

`Shelf`
    A boolean `Series`, same length as the source, `true` at every non-survivor
    duplicate position.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Default policy — keep the first occurrence of each value.

<!-- example: table/reference/shelf/duplicated_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Kumasi", "Tema"}));
  auto out = cities.duplicated();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  true
3  false
4  true
ptype: Series
```
<!-- /example -->

### Example 2

`keep_last = true` flips which occurrence survives.

<!-- example: table/reference/shelf/duplicated_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto cities = Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Kumasi", "Tema"}));
  auto out2 = cities.duplicated(false, true);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  false
3  false
4  false
ptype: Series
```
<!-- /example -->

### Example 3

`keep_first` and `keep_last` cannot both be `true`.

<!-- example: table/reference/shelf/duplicated_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto cities = Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Kumasi", "Tema"}));
  try {
    auto bad = cities.duplicated(true, true);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::duplicated: keep_first and keep_last cannot both be true
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/duplicated_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto cities = Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Kumasi", "Tema"}));
  Shelf bad;
  try {
    auto out2 = bad.duplicated(false, true);
  } catch (const pluss::Error& e) {
    std::cout << "duplicated: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
duplicated: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::repeated`](repeated.md): mark *every* member of a repeated group
  (including the would-be survivor), rather than just the followers.
- [`Shelf::distinct`](distinct.md): the deduplicated values themselves,
  instead of a boolean mask over the original positions.
- [`Shelf::filter`](filter.md): apply the mask this method returns to
  actually drop or keep rows.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dtype.html">
    <span class="label">Previous</span>
    <span class="title">dtype</span>
  </a>
  <a class="next-link" href="encode.html">
    <span class="label">Next</span>
    <span class="title">encode</span>
  </a>
</div>


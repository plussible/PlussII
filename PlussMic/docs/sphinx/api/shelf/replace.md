<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e2c3811533f7 -->

# Shelf::replace

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
// Text substring/regex replace (Note payload only)
Shelf Shelf::replace(std::string_view from, std::string_view to) const
Shelf Shelf::replace(std::string_view from,
                      std::string_view to,
                      const TextOptions& options) const

// Whole-value replace, by payload kind
Shelf Shelf::replace(double from, double to) const
Shelf Shelf::replace(double from, pluss::null_t to) const
Shelf Shelf::replace(pluss::null_t from, double to) const
Shelf Shelf::replace(const pluss::Series& from, const pluss::Series& to) const
Shelf Shelf::replace(const pluss::Series& from, pluss::null_t to) const
Shelf Shelf::replace(pluss::null_t from, const pluss::Series& to) const
Shelf Shelf::replace(const pluss::Note& from, const pluss::Note& to) const
Shelf Shelf::replace(const pluss::Note& from, pluss::null_t to) const
Shelf Shelf::replace(pluss::null_t from, const pluss::Note& to) const
Shelf Shelf::replace(const pluss::Timeline& from, const pluss::Timeline& to) const
Shelf Shelf::replace(const pluss::Timeline& from, pluss::null_t to) const
Shelf Shelf::replace(pluss::null_t from, const pluss::Timeline& to) const
Shelf Shelf::replace(const pluss::Duration& from, const pluss::Duration& to) const
Shelf Shelf::replace(const pluss::Duration& from, pluss::null_t to) const
Shelf Shelf::replace(pluss::null_t from, const pluss::Duration& to) const
```

## What It Does

`replace()` covers two conceptually different operations that happen to share a name:

- **Text substring/regex replace** — `replace(from, to)` and
  `replace(from, to, TextOptions)` — replaces occurrences of a substring or regex
  pattern *within* each cell's text. Requires a `Note`-kind shelf. This is the same
  operation family as [`split()`](split.md) and the rest of the string/text methods.
- **Whole-value replace** — every other overload — replaces cells whose **entire
  value** exactly equals `from` with `to`, the way a lookup-table substitution works.
  The C++ type of `from`/`to` determines which payload kind participates: `double`
  pairs with a `Series`-kind shelf, a scalar `pluss::Note` pairs with a `Note`-kind
  shelf (matching the **whole cell's text**, not a substring), a scalar
  `pluss::Timeline` pairs with a `Timeline`-kind shelf, and a scalar
  `pluss::Duration` pairs with a `Duration`-kind shelf. The `pluss::Series`
  scalar-wrapper overloads are typed convenience forms that unwrap to the `double`
  overload; passing `pluss::null_t` for `from` fills nulls (equivalent to
  [`fillnull()`](fillnull.md)), and passing it for `to` nullifies matching cells.

```{danger} replace(Note, Note) is whole-cell exact match, not substring replace
It is easy to reach for `replace()` on a `Note` shelf and land on the wrong overload.
`replace("Tema", "Tamale")` (two `std::string_view` arguments) replaces the
**substring** `"Tema"` wherever it occurs inside each cell — a cell like
`"Tema West"` becomes `"Tamale West"`. `replace(pluss::make_note({"Tema"}),
pluss::make_note({"Tamale"}))` (two scalar `pluss::Note` arguments) instead requires
the **entire cell** to equal `"Tema"` exactly — `"Tema West"` is left completely
unchanged, since it isn't *equal to* `"Tema"`, only *contains* it. See Example 6 for
both side by side on the same data.
```

```{note} replace(from, to) and replace(from, to, {}) are byte-identical
When `options` is left at its default (`regex = false`, `case_sensitive = true`,
`limit = -1`), the three-argument text overload takes a fast path straight to the
same underlying primitive the two-argument overload uses. There is no behavioral
difference between the two spellings.
```

- Two unrelated operations share the `replace()` name — substring/regex replace on
  `Note` text, and whole-value exact-match replace across any payload kind. See the
  danger box above.
- `replace(from, to)` and `replace(from, to, {})` (the text overloads) are the exact
  same operation.
- Whole-value replace requires `from`/`to` scalar wrapper objects (`numel() == 1` /
  `size() == 1`) — a multi-element `pluss::Series`/`pluss::Note`/etc. throws.
- `replace(Timeline, Timeline)` requires a `Timeline`-kind calling shelf;
  `replace(Duration, Duration)` requires a `Duration`-kind calling shelf. Neither
  accepts the other's payload kind.
- `replace(null_t, to)` is equivalent to [`fillnull(to)`](fillnull.md).
- `replace(from, null_t)` nullifies cells matching `from` rather than changing the
  shelf's kind.

## Parameters

**from** / **to**

The value(s) participating in the replacement. Their C++ type selects which
overload (and which payload kind) applies — see What It Does above.

**options** (`TextOptions`, text overload only)

`options.regex` (default `false`): treat `from` as a regular expression instead
of literal text; supports `$1`, `$2`, ... backreferences in `to`.
`options.case_sensitive` (default `true`): when `false`, matching ignores case
(ASCII fold), but `to` is inserted exactly as given. `options.limit` (default
`-1`): caps the number of replacements per cell; matches never overlap.
`options.prefix` is not used by `replace()`.

## Returns

`Shelf`
    A new shelf, same length and kind as `*this` (except a `to = pluss::null_t`
    result, which nullifies matching cells rather than changing their kind).

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The default text overload: literal, case-sensitive, unlimited substring replacement.

<!-- example: table/reference/shelf/replace_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = Shelf(pluss::make_note({"cat and cat", "Cat there", "no match", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  std::cout << cities; std::cout << "\n";

  auto out1 = cities.replace("cat", "dog");
  std::cout << out1; std::cout << "\n";
  return 0;
}
```

Output

```text
0  cat and cat
1  Cat there
2  no match
3  NULL
ptype: Note

0  dog and dog
1  Cat there
2  no match
3  NULL
ptype: Note
```
<!-- /example -->

### Example 2

`case_sensitive = false`: matching ignores case, but the replacement text is still inserted literally as given.

<!-- example: table/reference/shelf/replace_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto cities = Shelf(pluss::make_note({"cat and cat", "Cat there", "no match", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  auto out2 = cities.replace("cat", "dog", {.case_sensitive = false});
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  dog and dog
1  dog there
2  no match
3  NULL
ptype: Note
```
<!-- /example -->

### Example 3

`limit` caps replacements per cell, and matches never overlap.

<!-- example: table/reference/shelf/replace_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"banana", "aardvark", "xyz"}));
  auto out3 = words.replace("a", "X", {.limit = 2});
  std::cout << out3; std::cout << "\n";
  return 0;
}
```

Output

```text
0  bXnXna
1  XXrdvark
2  xyz
ptype: Note
```
<!-- /example -->

### Example 4

Regex mode with backreferences: swap the two sides of an `@` using capture groups.

<!-- example: table/reference/shelf/replace_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto emails = Shelf(pluss::make_note({"alice@example", "bob@test", "invalid"}));
  auto out4 = emails.replace(R"((\w+)@(\w+))", "$2#$1", {.regex = true});
  std::cout << out4; std::cout << "\n";
  return 0;
}
```

Output

```text
0  example#alice
1  test#bob
2  invalid
ptype: Note
```
<!-- /example -->

### Example 5

Whole-value numeric replace: cells that exactly equal `from` become `to`; everything else is untouched. Requires a `Series`-kind shelf.

<!-- example: table/reference/shelf/replace_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto codes = Shelf(pluss::make_series({404.0, 200.0, 404.0, 500.0}));
  auto out5 = codes.replace(404.0, 0.0);
  std::cout << out5; std::cout << "\n";
  return 0;
}
```

Output

```text
0  0
1  200
2  0
3  500
ptype: Series
```
<!-- /example -->

### Example 6

The critical distinction from the danger box above: substring replace vs. whole-cell exact-match replace, on the same data.

<!-- example: table/reference/shelf/replace_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto towns = Shelf(pluss::make_note({"Tema", "Tema West", "Kumasi"}));

  auto substring = towns.replace("Tema", "Tamale");
  auto exact = towns.replace(pluss::make_note({"Tema"}), pluss::make_note({"Tamale"}));
  std::cout << substring; std::cout << "\n";
  std::cout << exact; std::cout << "\n";
  return 0;
}
```

Output

```text
0  Tamale
1  Tamale West
2  Kumasi
ptype: Note

0  Tamale
1  Tema West
2  Kumasi
ptype: Note
```
<!-- /example -->

### Example 7

Whole-value replace can also target-and-nullify (`to = null`) or fill-nulls-only (`from = null`, equivalent to [`fillnull()`](fillnull.md)).

<!-- example: table/reference/shelf/replace_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(pluss::make_series({-1.0, 12.5, -1.0, 30.0}));

  auto nullified = readings.replace(-1.0, pluss::series::null);
  auto filled = nullified.replace(pluss::series::null, 0.0);
  std::cout << nullified; std::cout << "\n";
  std::cout << filled; std::cout << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  12.5
2  NULL
3  30
ptype: Series

0  0
1  12.5
2  0
3  30
ptype: Series
```
<!-- /example -->

### Example 8

A `pluss::Series` scalar wrapper is a typed convenience form — it unwraps to the same `double` overload as Example 5.

<!-- example: table/reference/shelf/replace_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto codes = Shelf(pluss::make_series({404.0, 200.0, 404.0, 500.0}));
  auto out5 = codes.replace(404.0, 0.0);
  auto via_series = codes.replace(pluss::make_series({404.0}), pluss::make_series({0.0}));
  // via_series is identical to out5 from Example 5.
  std::cout << via_series << "\n";
  return 0;
}
```

Output

```text
0  0
1  200
2  0
3  500
ptype: Series
```
<!-- /example -->

### Example 9

Whole-value replace on a `Timeline`-kind shelf: cells equal to a given timestamp are swapped for another.

<!-- example: table/reference/shelf/replace_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto events = Shelf(pluss::make_timeline(
      {"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", "2024-01-01T00:00:00Z"}));
  auto out9 = events.replace(
      pluss::make_timeline({"2024-01-01T00:00:00Z"}),
      pluss::make_timeline({"2024-06-15T00:00:00Z"}));
  std::cout << out9; std::cout << "\n";
  auto gaps = Shelf(pluss::duration::nanos({1'000'000'000LL, 9, -2'000'000'000LL}));

  auto out9b = gaps.replace(pluss::duration::nanos(9), pluss::duration::nanos(-11));
  std::cout << "check: " << std::boolalpha << (out9b.as_duration().host() ==
         std::vector<std::int64_t>({1'000'000'000LL, -11, -2'000'000'000LL})) << "\n";

  auto nulled = out9b.replace(pluss::duration::nanos(-11), pluss::series::null);
  std::cout << "check: " << std::boolalpha << (nulled.isnull().as_series().host<bool>() ==
         std::vector<bool>({false, true, false})) << "\n";
  return 0;
}
```

Output

```text
0  2024-06-15
1  2024-01-02
2  2024-06-15
ptype: Timeline

check: true
check: true
```
<!-- /example -->

### Example 10

Payload-kind mismatches throw.

<!-- example: table/reference/shelf/replace_10.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  try {
    auto bad = numbers.replace("1", "one");
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  try {
    auto bad2 = numbers.replace("1", "one", TextOptions{});
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }

  auto notes = Shelf(pluss::make_note({"a", "b"}));
  try {
    auto bad3 = notes.replace(1.0, 2.0);
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::replace: expected Note payload
Shelf::replace: expected Note payload
Shelf::replace(double, double) is only valid for Series payload
```
<!-- /example -->

### Example 11

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/replace_11.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto codes = Shelf(pluss::make_series({404.0, 200.0, 404.0, 500.0}));
  Shelf bad;
  try {
    auto out5 = bad.replace(404.0, 0.0);
  } catch (const pluss::Error& e) {
    std::cout << "replace: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
replace: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::fillnull`](fillnull.md): fill nulls with a value directly — what
  `replace(null_t, to)` delegates to.
- [`Shelf::split`](split.md) / [`Shelf::partition`](partition.md): other members
  of the substring-oriented text family, sharing `TextOptions`.
- [`Shelf::eq`](eq.md): produce the boolean mask `replace()`'s whole-value overloads
  compute internally, if you need the mask itself rather than the replaced values.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="repeated.html">
    <span class="label">Previous</span>
    <span class="title">repeated</span>
  </a>
  <a class="next-link" href="rfloordiv.html">
    <span class="label">Next</span>
    <span class="title">rfloordiv</span>
  </a>
</div>


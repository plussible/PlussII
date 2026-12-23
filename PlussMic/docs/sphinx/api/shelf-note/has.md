<!-- pluss-hand-authored -->

# ShelfNoteAccessor::has

[Back to ShelfNoteAccessor API Reference](../../shelf_note_accessor_api_reference)

## Signature

```cpp
Shelf ShelfNoteAccessor::has(std::string_view needle, const TextOptions& options = {}) const
```

## What It Does

Checks each cell of the bound shelf for the presence of `needle` anywhere in the
cell, replacing each cell with a `Bool`. It's the general substring/pattern search on
this accessor — where [`starts()`](starts.md) and [`ends()`](ends.md) only check the
two ends of the string, `has()` looks everywhere, and it can be switched between a
plain literal search and a regular-expression search via `options`.

`TextOptions` (namespace-scope in `Shelf.h`, used unqualified) has four fields,
though only two matter to `has()`:

### `TextOptions` fields

| Field | Type | Default |
|---|---|---|
| `regex` | `bool` | `false` |
| `case_sensitive` | `bool` | `true` |
| `limit` | `std::int64_t` | `-1` |
| `prefix` | `std::string` | `"part"` |

That default (`{}`) makes a bare `has(needle)` call a **literal, case-sensitive
substring search** — `needle` is matched character-for-character, not compiled as a
pattern.

```{warning} Different from count()/findall()'s single-argument default
`has(needle)` with no `options` searches *literally*. This is easy to confuse with
[`count()`](count.md) and [`findall()`](findall.md), whose single-argument overloads
default internally to `{.regex = true}` instead — so `has(pattern)` and
`count(pattern)` treat the exact same string differently unless you pass `options`
explicitly. If a pattern with regex metacharacters (`.`, `*`, `+`, `(`, `|`, and so
on) doesn't seem to be matching under `has()`, this default is the first thing to
check — pass `{.regex = true}` explicitly to search by pattern instead of literal
text.
```

With `options.regex = true`, `needle` is compiled as an ECMAScript regular
expression and each cell is tested with `regex_search` — a *contains* semantics,
matching anywhere in the cell, not anchored to the whole string (contrast
[`fullmatch()`](fullmatch.md), which requires the whole cell to match).

`case_sensitive = false` works in both modes: for literal search it ASCII-folds both
the needle and the haystack before comparing; for regex search it compiles the
pattern with the `std::regex::icase` flag.

- Default `TextOptions{}` means literal, case-sensitive — unlike
  [`count()`](count.md) and [`findall()`](findall.md), whose single-argument
  overloads default to regex mode. See the warning above.
- `regex = true` uses *contains* semantics — for a whole-cell match use
  [`fullmatch()`](fullmatch.md), and for a start-anchored pattern use
  [`matches()`](matches.md).
- An invalid pattern under `options.regex = true` throws at the point `has()` is
  called.
- Changes the payload kind from `Note` to `Series` (`Bool`).
- A null cell on input stays null on output.
- Requires the bound shelf to be `Note`-kind, or the call throws.

## Parameters

**needle** (`std::string_view`)

The text to search for — a literal substring by default, or a regular expression
pattern when `options.regex` is `true`.

**options** (`TextOptions`, default `{}`)

`options.regex` (default `false`): treat `needle` as a regex pattern instead of
literal text. `options.case_sensitive` (default `true`): when `false`, the search
ignores case.

## Returns

`Shelf`
    A new `Bool`-typed `Series` shelf, same length as the bound shelf: `true`
    where the cell contains a match, `false` where it doesn't.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Default call: literal, case-sensitive substring search.

<!-- example: table/reference/shelf_note/has_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto logs = Shelf(pluss::make_note(
      {"ERROR: disk full", "warning: low memory", "INFO: restart ok", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  std::cout << logs; std::cout << "\n";

  auto out1 = logs.nt().has("ERROR");
  std::cout << out1; std::cout << "\n";
  return 0;
}
```

Output

```text
0  ERROR: disk full
1  warning: low memory
2  INFO: restart ok
3  NULL
ptype: Note

0  true
1  false
2  false
3  NULL
ptype: Series
```
<!-- /example -->

### Example 2

The `case_sensitive` toggle.

<!-- example: table/reference/shelf_note/has_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto logs = Shelf(pluss::make_note(
      {"ERROR: disk full", "warning: low memory", "INFO: restart ok", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  auto out2 = logs.nt().has("error");
  auto out3 = logs.nt().has("error", {.case_sensitive = false});
  std::cout << out2; std::cout << "\n";
  std::cout << out3; std::cout << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  false
3  NULL
ptype: Series

0  true
1  false
2  false
3  NULL
ptype: Series
```
<!-- /example -->

### Example 3

Regex mode: search by pattern instead of literal text.

<!-- example: table/reference/shelf_note/has_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto logs = Shelf(pluss::make_note(
      {"ERROR: disk full", "warning: low memory", "INFO: restart ok", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  auto out4 = logs.nt().has(R"(\d+)", {.regex = true});
  std::cout << out4; std::cout << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  false
3  NULL
ptype: Series
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_note/has_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto logs = Shelf(pluss::make_note(
      {"ERROR: disk full", "warning: low memory", "INFO: restart ok", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  Shelf bad;
  try {
    auto out1 = bad.nt().has("ERROR");
  } catch (const pluss::Error& e) {
    std::cout << "has: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
has: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ShelfNoteAccessor::starts`](starts.md) / [`ends()`](ends.md): narrower,
  options-free checks anchored to one end of the cell.
- [`ShelfNoteAccessor::matches`](matches.md) / [`fullmatch()`](fullmatch.md):
  regex-only checks anchored to the start, or to the whole cell.
- [`ShelfNoteAccessor::count`](count.md) / [`findall()`](findall.md): related
  pattern-search methods whose single-argument default is the *opposite* of
  `has()`'s.
- [`DataFrameNoteAccessor::has`](../dataframe-note/has.md): the multi-feature
  counterpart.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fullmatch.html">
    <span class="label">Previous</span>
    <span class="title">fullmatch</span>
  </a>
  <a class="next-link" href="indicate.html">
    <span class="label">Next</span>
    <span class="title">indicate</span>
  </a>
</div>


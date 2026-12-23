<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2b9579335027 -->

# DataFrameNoteAccessor::matches

[Back to DataFrameNoteAccessor API Reference](../../dataframe_note_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameNoteAccessor::matches(std::string_view pattern, bool full = false) const
```

## What It Does

Tests every selected text feature's cells against a regular expression,
replacing each cell with a `Bool`. The `full` flag switches between two
different anchoring behaviors:

- **`full = false`** (the default): the pattern is anchored to the **start**
  of the cell only — internally, `pattern` is wrapped as
  `"^(?:" + pattern + ")"` and searched with `regex_search`. A match at the
  beginning is enough; anything after the matched portion is ignored. This
  is *not* a full-string match, despite the method name — a pattern that
  matches only the first few characters of a longer cell still reports
  `true`.
- **`full = true`**: the pattern must match the **entire** cell,
  start to end (`regex_match` semantics) — equivalent to calling
  [`fullmatch(pattern)`](fullmatch.md) directly. In fact, `fullmatch()` is
  implemented as nothing more than `matches(pattern, true)`.

```{important} matches() without full=true is a start-anchored search, not a whole-cell match
The default call `matches(pattern)` only requires `pattern` to match
starting at position 0 — it does **not** require the match to consume the
whole cell. `matches("A[0-9]+")` against `"A123XYZ"` is `true`, because
`"A123"` matches starting at the beginning even though `"XYZ"` is left
over. If a whole-cell match is what's actually needed, pass `full = true`
or call [`fullmatch()`](fullmatch.md) — see Example 1 for the contrast.
```

- `full = false` (the default) is a start-anchored *search*, not a
  whole-string match — see the important callout above.
- `full = true` is identical to calling [`fullmatch()`](fullmatch.md)
  directly; `fullmatch()` is implemented purely in terms of this call.
- Changes the feature's payload kind from `Note` to `Series` (`Bool`).
- A null cell on input stays null on output.
- An invalid regex pattern throws at call time, before any row is
  evaluated.

## Parameters

**pattern** (`std::string_view`)

A regular expression pattern (ECMAScript syntax, via `std::regex`).

**full** (`bool`, default `false`)

`false`: match anchored at the start only. `true`: the pattern must
match the entire cell — identical to [`fullmatch(pattern)`](fullmatch.md).

## Returns

`DataFrame`
    A new frame with every selected feature replaced by a `Bool` Series:
    `true` where the cell matches, `false` where it doesn't.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The core distinction: a pattern that matches a prefix reports `true` under the default (`full = false`), but `false` once the whole cell is required to match (`full = true`).

<!-- example: table/reference/dataframe_note/matches_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto codes = DataFrame({
      {"code", Shelf(pluss::make_note(
          {"A123", "A123XYZ", "123A", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  std::cout << codes; std::cout << "\n";

  auto start_only = codes.nt().matches("A[0-9]+");
  std::cout << start_only; std::cout << "\n";

  auto whole_cell = codes.nt().matches("A[0-9]+", true);
  std::cout << whole_cell; std::cout << "\n";
  return 0;
}
```

Output

```text
==============
     | code   
--------------
0    | A123   
1    | A123XYZ
2    | 123A   
3    | NULL   
--------------
[4 cs x 1 feat]
============
     | code 
------------
0    | true 
1    | true 
2    | false
3    | NULL 
------------
[4 cs x 1 feat]
============
     | code 
------------
0    | true 
1    | false
2    | false
3    | NULL 
------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 2

`full = true` and [`fullmatch()`](fullmatch.md) are the exact same operation — this call is identical to `codes.nt().fullmatch("A[0-9]+")`.

<!-- example: table/reference/dataframe_note/matches_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto codes = DataFrame({
      {"code", Shelf(pluss::make_note(
          {"A123", "A123XYZ", "123A", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  auto same_as_fullmatch = codes.nt().matches("A[0-9]+", true);
  std::cout << same_as_fullmatch; std::cout << "\n";
  return 0;
}
```

Output

```text
============
     | code 
------------
0    | true 
1    | false
2    | false
3    | NULL 
------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

An invalid regex pattern throws immediately, before any row is evaluated.

<!-- example: table/reference/dataframe_note/matches_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto codes = DataFrame({
      {"code", Shelf(pluss::make_note(
          {"A123", "A123XYZ", "123A", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  try {
    auto bad = codes.nt().matches("[unclosed");
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::matches: invalid regular expression: The expression contained mismatched [ and ].
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_note/matches_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto codes = DataFrame({
      {"code", Shelf(pluss::make_note(
          {"A123", "A123XYZ", "123A", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  DataFrame bad;
  try {
    auto start_only = bad.nt().matches("A[0-9]+");
  } catch (const pluss::Error& e) {
    std::cout << "matches: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
matches: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameNoteAccessor::fullmatch`](fullmatch.md): the dedicated
  whole-cell-match method, equivalent to `matches(pattern, true)`.
- [`DataFrameNoteAccessor::has`](has.md): unanchored search — matches
  anywhere in the cell, not just at the start.
- [`DataFrameNoteAccessor::findall`](findall.md) / [`extract()`](extract.md):
  return the matched text itself, instead of just a boolean.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lstrip.html">
    <span class="label">Previous</span>
    <span class="title">lstrip</span>
  </a>
  <a class="next-link" href="normalize.html">
    <span class="label">Next</span>
    <span class="title">normalize</span>
  </a>
</div>


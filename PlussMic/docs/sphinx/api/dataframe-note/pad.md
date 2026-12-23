<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e1bbf4ebe786 -->

# DataFrameNoteAccessor::pad

[Back to DataFrameNoteAccessor API Reference](../../dataframe_note_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameNoteAccessor::pad(std::int64_t width,
                                      TextAlign align = TextAlign::Left,
                                      char fill = ' ') const
```

## What It Does

Grows every selected text feature's cells up to a target character `width`
by adding `fill` characters, positioning the original text according to
`align`:

### `TextAlign` values

| Value | Numeric value | Description |
|---|---|---|
| `Left` | `0` | — |
| `Right` | `1` | — |
| `Center` | `2` | — |

- **`TextAlign::Left`** (the default): the original text is left-aligned —
  fill characters are added on the **right**.
- **`TextAlign::Right`**: the original text is right-aligned — fill
  characters are added on the **left**. The classic use is zero-padding
  numeric-looking codes (`"7"` → `"0007"`).
- **`TextAlign::Center`**: fill is split between both sides. When the
  amount needed is odd, the **extra** fill character goes on the right
  (`left = needed / 2`, integer division; `right = needed - left`).

```{note} pad() only ever grows a cell, never shrinks it
If a cell is already at least `width` characters long, `pad()` leaves it
completely unchanged — there's no truncation mode. `width` is measured in
Unicode codepoints, the same unit [`length()`](length.md) counts (see that
page's caveat about codepoints vs. raw UTF-8 storage bytes).
```

```{tip} Padding is invisible in a rendered table when fill is a space
The default fill character is a space, and the plain-text table renderer
used throughout these docs *also* right-pads cells to align columns — so a
space-padded cell and the renderer's own column-alignment padding look
identical side by side. The examples below use a visible fill character
(`.`) for the alignment demonstrations so the padding itself is visible in
the rendered table; the practical zero-padding example (Example 2) uses
`'0'`, which is visible for the same reason.
```

- `pad()` only grows; a cell already at or beyond `width` is returned
  unchanged, never truncated.
- `width` is measured in Unicode codepoints, the same unit
  [`length()`](length.md) counts.
- `fill` is a single `char`, not a string — no multi-byte UTF-8 fill
  characters.
- `Center`'s extra fill character (when the amount needed is odd) always
  goes on the right.
- A space fill (the default) is visually indistinguishable from the
  rendered table's own column-alignment padding — see the tip above.
- A null cell on input stays null on output.
- `width < 0` throws `"Shelf::pad: width must be >= 0"`.

## Parameters

**width** (`std::int64_t`)

The target character width. Must be `>= 0` — `pad(-1)` throws
`"Shelf::pad: width must be >= 0"`.

**align** (`TextAlign`, default `TextAlign::Left`)

Where the fill characters go: `Left` pads on the right, `Right` pads
on the left, `Center` splits the fill (extra character on the right
for an odd amount).

**fill** (`char`, default `' '`)

The single character used to pad. Note this is a `char`, not a
`std::string_view` — multi-byte UTF-8 fill sequences aren't supported.

## Returns

`DataFrame`
    A new frame with every selected feature's text padded to `width`
    characters (or left unchanged, for cells already at or beyond that
    width).

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

All three alignments, side by side, using a visible `.` fill character so the padding itself is visible in the rendered table.

<!-- example: table/reference/dataframe_note/pad_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto codes = DataFrame({
      {"code", Shelf(pluss::make_note({"A", "BB", "CCCC", ""}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  std::cout << codes; std::cout << "\n";

  auto left = codes.nt().pad(6, TextAlign::Left, '.');
  auto right = codes.nt().pad(6, TextAlign::Right, '.');
  auto center = codes.nt().pad(6, TextAlign::Center, '.');
  return 0;
}
```

Output

```text
===========
     | code
-----------
0    | A   
1    | BB  
2    | CCCC
3    | NULL
-----------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 2

The practical, real-world use of `Right` alignment: zero-padding numeric-looking codes to a fixed width.

<!-- example: table/reference/dataframe_note/pad_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto ids = DataFrame({
      {"id", Shelf(pluss::make_note({"7", "42", "103", ""}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  std::cout << ids; std::cout << "\n";

  auto zero_padded = ids.nt().pad(4, TextAlign::Right, '0');
  std::cout << zero_padded; std::cout << "\n";
  return 0;
}
```

Output

```text
===========
     | id  
-----------
0    | 7   
1    | 42  
2    | 103 
3    | NULL
-----------
[4 cs x 1 feat]
===========
     | id  
-----------
0    | 0007
1    | 0042
2    | 0103
3    | NULL
-----------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

A cell already at or past the target width is left completely unchanged — `pad()` never truncates.

<!-- example: table/reference/dataframe_note/pad_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto codes = DataFrame({
      {"code", Shelf(pluss::make_note({"A", "BB", "CCCC", ""}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  auto unchanged = codes.nt().pad(3, TextAlign::Left, '.');
  std::cout << unchanged; std::cout << "\n";
  return 0;
}
```

Output

```text
===========
     | code
-----------
0    | A.. 
1    | BB. 
2    | CCCC
3    | NULL
-----------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 4

A negative `width` throws immediately.

<!-- example: table/reference/dataframe_note/pad_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto codes = DataFrame({
      {"code", Shelf(pluss::make_note({"A", "BB", "CCCC", ""}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  try {
    auto bad = codes.nt().pad(-1);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::pad: width must be >= 0
```
<!-- /example -->

### Example 5

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_note/pad_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto codes = DataFrame({
      {"code", Shelf(pluss::make_note({"A", "BB", "CCCC", ""}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  DataFrame bad;
  try {
    auto left = bad.nt().pad(6, TextAlign::Left, '.');
  } catch (const pluss::Error& e) {
    std::cout << "pad: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
pad: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameNoteAccessor::chars`](chars.md): the complementary
  shrink/slice operation.
- [`DataFrameNoteAccessor::length`](length.md): the character-count unit
  `width` is measured in.
- [`DataFrameNoteAccessor::strip`](strip.md): removes characters instead
  of adding them.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="normalize.html">
    <span class="label">Previous</span>
    <span class="title">normalize</span>
  </a>
  <a class="next-link" href="partition.html">
    <span class="label">Next</span>
    <span class="title">partition</span>
  </a>
</div>


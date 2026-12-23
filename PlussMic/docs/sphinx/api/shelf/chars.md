<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 99981b709fea -->

# Shelf::chars

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::chars(std::int64_t start,
                    std::optional<std::int64_t> stop = std::nullopt,
                    std::int64_t step = 1) const
```

## What It Does

Slices every cell of a `Note` (string) shelf the same way a string is sliced —
`chars(start, stop, step)` mirrors `s[start:stop:step]` exactly, including negative
indices (counted from the end) and a negative step (walking the string backwards).
Requires the shelf to be `Note`-kind. Each cell is split into individual characters
(Unicode codepoints, the same unit [`length()`](length.md) counts), the slice is
applied per-cell using that cell's own length, and the selected characters are
rejoined into the output string.

Because the slice bounds are evaluated per-cell using each cell's own length, cells of
different lengths in the same shelf can each keep a different *number* of characters
from the same `(start, stop, step)` call — exactly as it would if you ran the
equivalent string slice separately over each string.

- Requires the calling shelf to be `Note`-kind.
- Slices by Unicode codepoint, the same unit [`length()`](length.md) counts.
- Out-of-range `start`/`stop` values are clamped rather than throwing — only
  `step == 0` throws.
- Bounds are evaluated per-cell against that cell's own length, so a single call can
  keep a different number of characters from cells of different lengths (Examples 1
  and 2).
- A null cell on input stays null on output.

## Parameters

**start** (`std::int64_t`)

Index of the first character to include. Negative values count from the end of
the cell (`-1` is the last character). Out-of-range values are clamped, never
throw.

**stop** (`std::optional<std::int64_t>`, default `std::nullopt`)

Index one past the last character to include (exclusive), or the point to stop
just before when walking backwards. When omitted, defaults to "the end of the
string" if `step > 0`, or "all the way to the start" if `step < 0` — i.e.,
`chars(0)` returns the whole cell and `chars(-1, std::nullopt, -1)` reverses it.

**step** (`std::int64_t`, default `1`)

Stride between characters. `1` takes every character in order; `2` takes every
other character; a negative step walks backwards. Must not be `0` —
`chars(0, std::nullopt, 0)` throws `"Shelf::chars: step cannot be zero"`.

## Returns

`Shelf`
    A new `Note`-kind shelf, same length as `*this`, holding the sliced text.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A plain forward range: `chars(0, 5)` keeps the first five characters of each cell (or fewer, if the cell is shorter).

<!-- example: table/reference/shelf/chars_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"hello world", "Accra", "ab", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  auto out1 = words.chars(0, 5);
  std::cout << out1; std::cout << "\n";
  return 0;
}
```

Output

```text
0  hello
1  Accra
2  ab
3  NULL
ptype: Note
```
<!-- /example -->

### Example 2

A negative `start` counts from the end: `chars(-5)` keeps the last five characters of each cell (with `stop` defaulted to "the end").

<!-- example: table/reference/shelf/chars_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"hello world", "Accra", "ab", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  auto out2 = words.chars(-5);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  world
1  Accra
2  ab
3  NULL
ptype: Note
```
<!-- /example -->

### Example 3

A negative `step` walks backwards — `chars(-1, std::nullopt, -1)` is the idiomatic way to reverse a string with this method, exactly like a slice with step `-1`.

<!-- example: table/reference/shelf/chars_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"hello world", "Accra", "ab", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  auto out3 = words.chars(-1, std::nullopt, -1);
  std::cout << out3; std::cout << "\n";
  return 0;
}
```

Output

```text
0  dlrow olleh
1  arccA
2  ba
3  NULL
ptype: Note
```
<!-- /example -->

### Example 4

A `step` greater than 1 takes every Nth character — `chars(0, std::nullopt, 2)` keeps every other character starting from the first.

<!-- example: table/reference/shelf/chars_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"hello world", "Accra", "ab", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  auto out4 = words.chars(0, std::nullopt, 2);
  std::cout << out4; std::cout << "\n";
  return 0;
}
```

Output

```text
0  hlowrd
1  Aca
2  a
3  NULL
ptype: Note
```
<!-- /example -->

### Example 5

`step = 0` throws — there's no sensible stride of zero.

<!-- example: table/reference/shelf/chars_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"hello world", "Accra", "ab", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  try {
    auto bad = words.chars(0, std::nullopt, 0);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::chars: step cannot be zero
```
<!-- /example -->

### Example 6

A non-`Note` shelf throws.

<!-- example: table/reference/shelf/chars_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  try {
    auto bad = numbers.chars(0, 2);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::chars: expected Note payload
```
<!-- /example -->

### Example 7

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/chars_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"hello world", "Accra", "ab", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  Shelf bad;
  try {
    auto out2 = bad.chars(-5);
  } catch (const pluss::Error& e) {
    std::cout << "chars: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
chars: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::length`](length.md): the character count that `chars()`'s implicit
  bounds (and any manual slicing math) are computed against.
- [`Shelf::pad`](pad.md): the complementary operation — grow a cell to a target
  width instead of slicing it down.
- [`Shelf::split`](split.md) / [`Shelf::partition`](partition.md): delimiter-based
  ways to break a cell into pieces, instead of position-based.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="cast.html">
    <span class="label">Previous</span>
    <span class="title">cast</span>
  </a>
  <a class="next-link" href="clip.html">
    <span class="label">Next</span>
    <span class="title">clip</span>
  </a>
</div>


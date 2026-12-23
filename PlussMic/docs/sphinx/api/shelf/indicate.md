<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 289054f2dfca -->

# Shelf::indicate

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
DataFrame Shelf::indicate(std::string_view delimiter = "|",
                           std::string prefix = "") const
```

## What It Does

Splits every cell of a `Note` (string) shelf on `delimiter`, collects every distinct
non-empty token seen anywhere in the shelf, and produces one `Bool` column per
distinct token ("level") — the classic one-hot / multi-label indicator ("dummy
variable") encoding, for a text shelf that holds delimiter-separated tags,
categories, or labels rather than a single value per cell. Requires the shelf to be
`Note`-kind. Column `<prefix><level>` is `true` for a row if `level` is one of that
row's tokens, `false` otherwise.

Levels are collected into a `std::set<std::string>`, so the output columns always
appear in **sorted (alphabetical) order** — not first-seen order, and not any order
tied to the input data's row sequence.

```{danger} indicate() never attaches a validity mask — invalid rows are just all-false, not NULL
Unlike every other method in this family, `indicate()`'s output columns carry **no
validity mask at all**. A row that was invalid on input doesn't show `NULL` in the
indicator columns — it shows `false` in every one of them, exactly the same as a row
that's genuinely valid but happens to match none of the levels. There is no way to
tell "this row is invalid" apart from "this row matched nothing" by looking at
`indicate()`'s output alone. See Example 1.
```

```{warning} An invalid row's hidden text can still create a phantom output column
The set of levels is collected from **every row's underlying text**, including rows
marked invalid — the delimiter split that builds the level set runs over the whole
shelf before any validity check happens. An invalid cell whose hidden underlying
text contains a token no valid row ever uses still produces its own indicator column,
one that's `false` for every row in the entire result (since no valid row can ever
match it, and the invalid row itself is skipped when indicators are actually
computed). See Example 2 — this is the same category of surprise documented on
[`split()`](split.md)'s single-delimiter overload.
```

- Requires the calling shelf to be `Note`-kind.
- Output columns are sorted alphabetically by token text, not by first-appearance
  order.
- No validity mask is attached to the result at all — invalid input rows show
  `false` everywhere, not `NULL`. See the danger box above.
- The level set is collected from every row's raw text regardless of validity, so an
  invalid row can introduce an all-false phantom column. See the warning above and
  Example 2.
- An empty `delimiter` throws `"Shelf::indicate: delimiter cannot be empty"`.

## Parameters

**delimiter** (`std::string_view`, default `"|"`)

The literal text to split each cell on before collecting tokens. Must not be
empty — `indicate("")` throws `"Shelf::indicate: delimiter cannot be empty"`.

**prefix** (`std::string`, default `""`)

Text prepended to each level to form its column name — with the default empty
prefix, a column is named exactly after the level text itself (e.g. a `"red"`
token produces a column literally named `red`).

## Returns

`DataFrame`
    A new frame with one `Bool` feature per distinct non-empty token seen in the
    shelf, sorted alphabetically by token text, named `<prefix><level>`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The default `"|"` delimiter, and the all-false-for-invalid-rows behavior from the danger box above.

<!-- example: table/reference/shelf/indicate_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_note({"red|blue", "blue|green", "red", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  std::cout << tagged; std::cout << "\n";

  auto out1 = tagged.indicate();
  std::cout << out1; std::cout << "\n";
  return 0;
}
```

Output

```text
0  red|blue
1  blue|green
2  red
3  NULL
ptype: Note

=================================
     | blue   green  red    x    
---------------------------------
0    | true   false  true   false
1    | true   true   false  false
2    | false  false  true   false
3    | false  false  false  false
---------------------------------
[4 cs x 4 feat]
```
<!-- /example -->

### Example 2

A custom delimiter and prefix, and the phantom-column effect from the warning above: row 3's hidden invalid text introduces a level no valid row ever uses.

<!-- example: table/reference/shelf/indicate_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto langs = Shelf(pluss::make_note({"pear, plum", "pear, fig", "just-one-word", "mars"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  std::cout << langs; std::cout << "\n";

  auto out2 = langs.indicate(", ", "know_");
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  pear, plum
1  pear, fig
2  just-one-word
3  NULL
ptype: Note

====================================================================
     | know_fig  know_just-one-word  know_mars  know_pear  know_plum
--------------------------------------------------------------------
0    | false     false               false      true       true     
1    | true      false               false      true       false    
2    | false     true                false      false      false    
3    | false     false               false      false      false    
--------------------------------------------------------------------
[4 cs x 5 feat]
```
<!-- /example -->

### Example 3

An empty delimiter throws immediately.

<!-- example: table/reference/shelf/indicate_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tagged = Shelf(pluss::make_note({"red|blue", "blue|green", "red", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  try {
    auto bad = tagged.indicate("");
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::indicate: delimiter cannot be empty
```
<!-- /example -->

### Example 4

A non-`Note` shelf throws.

<!-- example: table/reference/shelf/indicate_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  try {
    auto bad = numbers.indicate();
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::indicate: expected Note payload
```
<!-- /example -->

### Example 5

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/indicate_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto langs = Shelf(pluss::make_note({"pear, plum", "pear, fig", "just-one-word", "mars"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  Shelf bad;
  try {
    auto out2 = bad.indicate(", ", "know_");
  } catch (const pluss::Error& e) {
    std::cout << "indicate: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
indicate: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::split`](split.md): the same underlying delimiter-split mechanic,
  producing positional columns instead of one-hot level columns — and sharing the
  same invalid-row-inflates-output quirk on its single-delimiter overload.
- [`Shelf::has`](has.md): test for a single specific substring instead of
  enumerating every distinct delimited token.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="head.html">
    <span class="label">Previous</span>
    <span class="title">head</span>
  </a>
  <a class="next-link" href="info.html">
    <span class="label">Next</span>
    <span class="title">info</span>
  </a>
</div>


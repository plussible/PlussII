<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 289054f2dfca -->

# DataFrameNoteAccessor::indicate

[Back to DataFrameNoteAccessor API Reference](../../dataframe_note_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameNoteAccessor::indicate(std::string_view delimiter = "|",
                                           std::string prefix = "") const
```

## What It Does

Splits every cell of the **single selected text feature** on `delimiter`,
collects every distinct non-empty token seen anywhere in the column, and
produces one `Bool` column per distinct token ("level") — the classic
one-hot / multi-label indicator ("dummy variable") encoding, for a text
column that holds delimiter-separated tags, categories, or labels rather
than a single value per cell. Column `<prefix><level>` is `true` for a row
if `level` is one of that row's tokens, `false` otherwise.

Levels are collected into a `std::set<std::string>`, so the output columns
always appear in **sorted (alphabetical) order** — not first-seen order,
and not any order tied to the input data's row sequence.

```{important} indicate() requires exactly one selected feature
Like [`split()`](split.md), [`findall()`](findall.md), [`extract()`](extract.md),
and [`partition()`](partition.md), `indicate()` operates on exactly one
column — calling it through a multi-feature accessor throws
`"DataFrame::nt().indicate requires one feature"`.
```

```{danger} indicate() never attaches a validity mask — invalid rows are just all-false, not NULL
Unlike every other method on this accessor, `indicate()`'s output columns
carry **no validity mask at all**. A row that was invalid on input doesn't
show `NULL` in the indicator columns — it shows `false` in every one of
them, exactly the same as a row that's genuinely valid but happens to match
none of the levels. There is no way to tell "this row is invalid" apart
from "this row matched nothing" by looking at `indicate()`'s output alone.
See Example 1.
```

```{warning} An invalid row's hidden text can still create a phantom output column
The set of levels is collected from **every row's underlying text**,
including rows marked invalid — the delimiter split that builds the level
set runs over the whole column before any validity check happens. An
invalid cell whose hidden underlying text contains a token no valid row
ever uses still produces its own indicator column, one that's `false` for
every row in the entire result (since no valid row can ever match it, and
the invalid row itself is skipped when indicators are actually computed).
See Example 2 — this is the same category of surprise documented on
[`split()`](split.md)'s single-delimiter overload.
```

- Requires the accessor to be built from exactly **one** feature.
- Output columns are sorted alphabetically by token text, not by
  first-appearance order.
- No validity mask is attached to the result at all — invalid input rows
  show `false` everywhere, not `NULL`. See the danger box above.
- The level set is collected from every row's raw text regardless of
  validity, so an invalid row can introduce an all-false phantom column.
  See the warning above and Example 2.
- An empty `delimiter` throws `"Shelf::indicate: delimiter cannot be
  empty"`.

## Parameters

**delimiter** (`std::string_view`, default `"|"`)

The literal text to split each cell on before collecting tokens. Must
not be empty — `indicate("")` throws `"Shelf::indicate: delimiter
cannot be empty"`.

**prefix** (`std::string`, default `""`)

Text prepended to each level to form its column name — with the
default empty prefix, a column is named exactly after the level text
itself (e.g. a `"red"` token produces a column literally named `red`).

## Returns

`DataFrame`
    A new frame with the selected column replaced by one `Bool` column per
    distinct non-empty token seen in the column, sorted alphabetically by
    token text, named `<prefix><level>`.

## Practical Examples

### Example 1

The default `"|"` delimiter, and the all-false-for-invalid-rows behavior from the danger box above.

<!-- example: table/reference/dataframe_note/indicate_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = DataFrame({
      {"tags", Shelf(pluss::make_note(
          {"red|blue", "blue|green", "red", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  std::cout << tagged; std::cout << "\n";

  auto out1 = tagged.features({"tags"}).nt().indicate();
  std::cout << out1; std::cout << "\n";
  return 0;
}
```

Output

```text
=================
     | tags      
-----------------
0    | red|blue  
1    | blue|green
2    | red       
3    | NULL      
-----------------
[4 cs x 1 feat]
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

<!-- example: table/reference/dataframe_note/indicate_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto langs = DataFrame({
      {"langs", Shelf(pluss::make_note(
          {"pear, plum", "pear, fig", "just-one-word", "mars"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  std::cout << langs; std::cout << "\n";

  auto out2 = langs.features({"langs"}).nt().indicate(", ", "know_");
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
====================
     | langs        
--------------------
0    | pear, plum   
1    | pear, fig    
2    | just-one-word
3    | NULL         
--------------------
[4 cs x 1 feat]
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

<!-- example: table/reference/dataframe_note/indicate_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tagged = DataFrame({
      {"tags", Shelf(pluss::make_note(
          {"red|blue", "blue|green", "red", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  try {
    auto bad = tagged.features({"tags"}).nt().indicate("");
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

## See Also

- [`DataFrameNoteAccessor::split`](split.md): the same underlying
  delimiter-split mechanic, producing positional columns instead of
  one-hot level columns — and sharing the same invalid-row-inflates-output
  quirk on its single-delimiter overload.
- [`DataFrameNoteAccessor::has`](has.md): test for a single specific
  substring instead of enumerating every distinct delimited token.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="has.html">
    <span class="label">Previous</span>
    <span class="title">has</span>
  </a>
  <a class="next-link" href="length.html">
    <span class="label">Next</span>
    <span class="title">length</span>
  </a>
</div>


<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 029327cebf07 -->

# DataFrameNoteAccessor::ends

[Back to DataFrameNoteAccessor API Reference](../../dataframe_note_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameNoteAccessor::ends(std::string_view suffix) const
```

## What It Does

Checks every selected text feature's cells for a literal, case-sensitive
suffix match, replacing each cell with a `Bool` — `true` where the cell's
text ends with `suffix`, `false` where it doesn't. This is the mirror image
of [`starts()`](starts.md): same single-overload, no-options shape, just
anchored at the end of the string instead of the beginning. As with every
boolean-producing method on this accessor, the feature's payload kind
changes from `Note` to `Series` (`Bool`).

`ends()` has exactly one overload — always literal, always case-sensitive,
no regex mode. For a case-insensitive or pattern-based suffix check, use
[`has()`](has.md) with a `TextOptions` and a trailing anchor (e.g.
`has("suffix$", {.regex = true})`), or normalize case first with
[`lower()`](lower.md)/[`casefold()`](casefold.md).

- Case-sensitive, literal comparison only — no regex mode, no
  case-insensitivity toggle. See Example 2 for the normalize-then-check
  pattern that works around this.
- Changes the feature's payload kind from `Note` to `Series` (`Bool`).
- A null cell on input stays null on output.
- Pairs naturally with `DataFrame::filter()` (via `.features(name)` to pull
  the single-column `Shelf` result out) to keep only matching rows — see
  [`starts()`](starts.md)'s Example 2 for the pattern.

## Parameters

**suffix** (`std::string_view`)

The literal text to check for at the end of each cell. An empty suffix
matches every non-null cell (every string ends with the empty string).

## Returns

`DataFrame`
    A new frame with every selected feature replaced by a `Bool` Series:
    `true` where the cell ends with `suffix`, `false` where it doesn't.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Check a filenames feature for a literal, case-sensitive suffix.

<!-- example: table/reference/dataframe_note/ends_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto files = DataFrame({
      {"filename", Shelf(pluss::make_note(
          {"report.pdf", "notes.PDF", "summary.docx", "invoice.pdf"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  std::cout << files; std::cout << "\n";

  auto out = files.nt().ends(".pdf");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | filename    
-------------------
0    | report.pdf  
1    | notes.PDF   
2    | summary.docx
3    | NULL        
-------------------
[4 cs x 1 feat]
===============
     | filename
---------------
0    | true    
1    | false   
2    | false   
3    | NULL    
---------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 2

Case-insensitive suffix matching by normalizing first: chain [`lower()`](lower.md) ahead of `ends()` to catch both `".pdf"` and `".PDF"`.

<!-- example: table/reference/dataframe_note/ends_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto files = DataFrame({
      {"filename", Shelf(pluss::make_note(
          {"report.pdf", "notes.PDF", "summary.docx", "invoice.pdf"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  auto out2 = files.nt().lower().nt().ends(".pdf");
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
===============
     | filename
---------------
0    | true    
1    | true    
2    | false   
3    | NULL    
---------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

An empty suffix matches every valid cell, regardless of content — symmetric with `starts("")`.

<!-- example: table/reference/dataframe_note/ends_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto files = DataFrame({
      {"filename", Shelf(pluss::make_note(
          {"report.pdf", "notes.PDF", "summary.docx", "invoice.pdf"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  auto trivial = files.nt().ends("");
  std::cout << trivial; std::cout << "\n";
  return 0;
}
```

Output

```text
===============
     | filename
---------------
0    | true    
1    | true    
2    | true    
3    | NULL    
---------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_note/ends_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto files = DataFrame({
      {"filename", Shelf(pluss::make_note(
          {"report.pdf", "notes.PDF", "summary.docx", "invoice.pdf"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  DataFrame bad;
  try {
    auto out = bad.nt().ends(".pdf");
  } catch (const pluss::Error& e) {
    std::cout << "ends: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ends: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameNoteAccessor::starts`](starts.md): the same check anchored at
  the start of the cell instead of the end.
- [`DataFrameNoteAccessor::has`](has.md): substring search anywhere in the
  cell, with optional regex and case-insensitive modes.
- [`DataFrameNoteAccessor::lower`](lower.md) / [`casefold()`](casefold.md):
  normalize case ahead of a case-insensitive suffix check, as in Example 2.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="encode.html">
    <span class="label">Previous</span>
    <span class="title">encode</span>
  </a>
  <a class="next-link" href="extract.html">
    <span class="label">Next</span>
    <span class="title">extract</span>
  </a>
</div>


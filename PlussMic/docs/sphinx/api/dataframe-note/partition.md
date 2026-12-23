<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7ef94413804f -->

# DataFrameNoteAccessor::partition

[Back to DataFrameNoteAccessor API Reference](../../dataframe_note_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameNoteAccessor::partition(std::string_view separator,
                                            std::string prefix = "part") const
```

## What It Does

Splits every cell of the **single selected text feature** at the *first*
occurrence of a literal `separator`, always producing exactly **three**
output columns: the text before the separator, the separator itself, and
the text after it. It's a narrower, simpler cousin of [`split()`](split.md)
— always literal (no regex), always stops at the first match, and always
exactly three columns regardless of the input.

```{important} partition() requires exactly one selected feature
Like [`split()`](split.md), [`findall()`](findall.md), [`extract()`](extract.md),
and [`indicate()`](indicate.md), `partition()` operates on exactly one
column — calling it through a multi-feature accessor throws
`"DataFrame::nt().partition requires one feature"`.
```

```{important} A missing separator produces empty strings, not NULL
When `separator` doesn't occur in a cell at all, that row's middle and
third columns are set to the **empty string** `""`, not `NULL` — the row
itself is still valid, it simply had nothing to split. This is a
meaningfully different behavior from [`split()`](split.md) and
[`findall()`](findall.md), where a row that produced fewer pieces than the
widest row gets genuine `NULL`s in the missing columns. `partition()`'s
validity for all three output columns is copied directly from the
*original row's own validity* — a valid input row is valid in all three
output columns even when the separator wasn't found; only a row that was
already invalid on input produces `NULL` in all three. See Example 1.
```

- Requires the accessor to be built from exactly **one** feature.
- Always literal (no regex mode) and always stops at the *first*
  occurrence — for a regex-aware or multi-way split, use [`split()`](split.md)
  or [`findall()`](findall.md).
- Always produces exactly three output columns, regardless of the input.
- A missing separator yields empty strings in the second and third
  columns, not `NULL` — see the important callout above. Only a row that
  was already invalid on input produces `NULL` in any of the three
  columns.
- An empty `separator` throws `"Shelf::partition: separator cannot be
  empty"`.

## Parameters

**separator** (`std::string_view`)

The literal text to split on. Must not be empty — `partition("")`
throws `"Shelf::partition: separator cannot be empty"`.

**prefix** (`std::string`, default `"part"`)

Base name for the three output columns: `<prefix>_0` (before),
`<prefix>_1` (the separator, or `""` if not found), `<prefix>_2`
(after, or `""` if not found).

## Returns

`DataFrame`
    A new frame with the selected column replaced by exactly three
    columns: `<prefix>_0`, `<prefix>_1`, `<prefix>_2`.

## Practical Examples

### Example 1

The core behavior, including the not-found case's empty strings and the genuinely-invalid row's `NULL`s, side by side.

<!-- example: table/reference/dataframe_note/partition_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto entries = DataFrame({
      {"entry", Shelf(pluss::make_note(
          {"key=value", "no-equals", "a=b=c", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  std::cout << entries; std::cout << "\n";

  auto out1 = entries.features({"entry"}).nt().partition("=");
  std::cout << out1; std::cout << "\n";
  return 0;
}
```

Output

```text
================
     | entry    
----------------
0    | key=value
1    | no-equals
2    | a=b=c    
3    | NULL     
----------------
[4 cs x 1 feat]
================================
     | part_0     part_1  part_2
--------------------------------
0    | key        =       value 
1    | no-equals                
2    | a          =       b=c   
3    | NULL       NULL    NULL  
--------------------------------
[4 cs x 3 feat]
```
<!-- /example -->

### Example 2

A custom column prefix.

<!-- example: table/reference/dataframe_note/partition_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto entries = DataFrame({
      {"entry", Shelf(pluss::make_note(
          {"key=value", "no-equals", "a=b=c", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  auto out2 = entries.features({"entry"}).nt().partition("=", "kv");
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
=============================
     | kv_0       kv_1  kv_2 
-----------------------------
0    | key        =     value
1    | no-equals             
2    | a          =     b=c  
3    | NULL       NULL  NULL 
-----------------------------
[4 cs x 3 feat]
```
<!-- /example -->

### Example 3

An empty separator throws immediately.

<!-- example: table/reference/dataframe_note/partition_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto entries = DataFrame({
      {"entry", Shelf(pluss::make_note(
          {"key=value", "no-equals", "a=b=c", "x"}),
          pluss::make_series(std::vector<bool>{true, true, true, false}))},
  });
  try {
    auto bad = entries.features({"entry"}).nt().partition("");
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::partition: separator cannot be empty
```
<!-- /example -->

## See Also

- [`DataFrameNoteAccessor::split`](split.md): the more general,
  possibly-regex, unlimited-pieces sibling of this method — and one with
  genuine `NULL`-padding instead of empty strings for missing pieces.
- [`DataFrameNoteAccessor::findall`](findall.md) / [`extract()`](extract.md):
  other single-feature, column-expanding methods on this accessor.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="pad.html">
    <span class="label">Previous</span>
    <span class="title">pad</span>
  </a>
  <a class="next-link" href="replace.html">
    <span class="label">Next</span>
    <span class="title">replace</span>
  </a>
</div>


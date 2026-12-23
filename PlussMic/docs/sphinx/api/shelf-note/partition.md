<!-- pluss-hand-authored -->

# ShelfNoteAccessor::partition

[Back to ShelfNoteAccessor API Reference](../../shelf_note_accessor_api_reference)

## Signature

```cpp
DataFrame ShelfNoteAccessor::partition(std::string_view separator,
                                        std::string prefix = "part") const
```

## What It Does

Splits every cell of the bound shelf at the *first* occurrence of a literal
`separator`, always producing exactly **three** output columns: the text before
the separator, the separator itself, and the text after it — a direct forward to
[`Shelf::partition()`](../shelf/partition.md). Requires the bound shelf to be
`Note`-kind. Narrower and simpler than [`split()`](split.md): always literal (no
regex), always stops at the first match, always exactly three columns.

```{important} A missing separator produces empty strings, not NULL
When `separator` doesn't occur in a cell at all, that row's middle and third
columns are the **empty string** `""`, not `NULL` — the row itself is still
valid. Only a row that was already invalid on input produces `NULL` in all three
output columns. See Example 1.
```

- `ShelfNoteAccessor::partition()` is a one-line forward to
  [`Shelf::partition()`](../shelf/partition.md) — identical behavior and
  throws.
- Always literal (no regex) and always stops at the *first* occurrence — for a
  regex-aware or multi-way split, use [`split()`](split.md).
- Always produces exactly three output columns, regardless of input.
- An empty `separator` throws.

## Parameters

**separator** (`std::string_view`)

The literal text to split on. Must not be empty.

**prefix** (`std::string`, default `"part"`)

Base name for the three output columns: `<prefix>_0` (before), `<prefix>_1` (the
separator, or `""` if not found), `<prefix>_2` (after, or `""` if not found).

## Returns

`DataFrame`
    A new frame with exactly three features: `<prefix>_0`, `<prefix>_1`,
    `<prefix>_2`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The not-found case's empty strings vs. a genuinely invalid row's `NULL`s, via the accessor.

<!-- example: table/reference/shelf_note/partition_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto entries = Shelf(pluss::make_note({"key=value", "no-equals", "a=b=c", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  auto out = entries.nt().partition("=");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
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

<!-- example: table/reference/shelf_note/partition_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto entries = Shelf(pluss::make_note({"key=value", "no-equals", "a=b=c", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  auto out2 = entries.nt().partition("=", "kv");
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

An empty separator throws — the same message [`Shelf::partition()`](../shelf/partition.md) produces directly.

<!-- example: table/reference/shelf_note/partition_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto entries = Shelf(pluss::make_note({"key=value", "no-equals", "a=b=c", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  try {
    auto bad = entries.nt().partition("");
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

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_note/partition_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto entries = Shelf(pluss::make_note({"key=value", "no-equals", "a=b=c", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  Shelf bad;
  try {
    auto out = bad.nt().partition("=");
  } catch (const pluss::Error& e) {
    std::cout << "partition: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
partition: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::partition`](../shelf/partition.md): the direct, non-accessor form
  this method forwards to.
- [`ShelfNoteAccessor::split`](split.md): the more general, possibly-regex,
  unlimited-pieces sibling, with genuine `NULL`-padding instead of empty
  strings.
- [`ShelfNoteAccessor::extract`](extract.md): regex capture-group extraction
  into columns.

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


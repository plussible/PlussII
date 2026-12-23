<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7ef94413804f -->

# Shelf::partition

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
DataFrame Shelf::partition(std::string_view separator,
                            std::string prefix = "part") const
```

## What It Does

Splits every cell of a `Note` (string) shelf at the *first* occurrence of a literal
`separator`, always producing exactly **three** output columns: the text before the
separator, the separator itself, and the text after it. Requires the shelf to be
`Note`-kind. It's a narrower, simpler cousin of [`split()`](split.md) — always
literal (no regex), always stops at the first match, and always exactly three columns
regardless of the input.

```{important} A missing separator produces empty strings, not NULL
When `separator` doesn't occur in a cell at all, that row's middle and third columns
are set to the **empty string** `""`, not `NULL` — the row itself is still valid, it
simply had nothing to split. This is a meaningfully different behavior from
[`split()`](split.md), where a row that produced fewer pieces than the widest row gets
genuine `NULL`s in the missing columns. `partition()`'s validity for all three output
columns is copied directly from the *original row's own validity* — a valid input row
is valid in all three output columns even when the separator wasn't found; only a row
that was already invalid on input produces `NULL` in all three. See Example 1.
```

- Requires the calling shelf to be `Note`-kind.
- Always literal (no regex mode) and always stops at the *first* occurrence — for a
  regex-aware or multi-way split, use [`split()`](split.md).
- Always produces exactly three output columns, regardless of the input.
- A missing separator yields empty strings in the second and third columns, not
  `NULL` — see the important callout above. Only a row that was already invalid on
  input produces `NULL` in any of the three columns.
- An empty `separator` throws `"Shelf::partition: separator cannot be empty"`.

## Parameters

**separator** (`std::string_view`)

The literal text to split on. Must not be empty — `partition("")` throws
`"Shelf::partition: separator cannot be empty"`.

**prefix** (`std::string`, default `"part"`)

Base name for the three output columns: `<prefix>_0` (before), `<prefix>_1` (the
separator, or `""` if not found), `<prefix>_2` (after, or `""` if not found).

## Returns

`DataFrame`
    A new frame with exactly three features: `<prefix>_0`, `<prefix>_1`, `<prefix>_2`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The core behavior, including the not-found case's empty strings and the genuinely-invalid row's `NULL`s, side by side.

<!-- example: table/reference/shelf/partition_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto entries = Shelf(pluss::make_note({"key=value", "no-equals", "a=b=c", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  std::cout << entries; std::cout << "\n";

  auto out1 = entries.partition("=");
  std::cout << out1; std::cout << "\n";
  return 0;
}
```

Output

```text
0  key=value
1  no-equals
2  a=b=c
3  NULL
ptype: Note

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

<!-- example: table/reference/shelf/partition_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto entries = Shelf(pluss::make_note({"key=value", "no-equals", "a=b=c", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  auto out2 = entries.partition("=", "kv");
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

<!-- example: table/reference/shelf/partition_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto entries = Shelf(pluss::make_note({"key=value", "no-equals", "a=b=c", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  try {
    auto bad = entries.partition("");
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

A non-`Note` shelf throws.

<!-- example: table/reference/shelf/partition_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  try {
    auto bad = numbers.partition("=");
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::partition: expected Note payload
```
<!-- /example -->

### Example 5

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/partition_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto entries = Shelf(pluss::make_note({"key=value", "no-equals", "a=b=c", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  Shelf bad;
  try {
    auto out2 = bad.partition("=", "kv");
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

- [`Shelf::split`](split.md): the more general, possibly-regex, unlimited-pieces
  sibling of this method — and one with genuine `NULL`-padding instead of empty
  strings for missing pieces.
- [`Shelf::extract`](extract.md): regex capture-group extraction into columns.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="pad.html">
    <span class="label">Previous</span>
    <span class="title">pad</span>
  </a>
  <a class="next-link" href="percentiles.html">
    <span class="label">Next</span>
    <span class="title">percentiles</span>
  </a>
</div>


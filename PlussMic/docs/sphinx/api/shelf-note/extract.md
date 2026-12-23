<!-- pluss-hand-authored -->

# ShelfNoteAccessor::extract

[Back to ShelfNoteAccessor API Reference](../../shelf_note_accessor_api_reference)

## Signature

```cpp
DataFrame ShelfNoteAccessor::extract(std::string_view pattern,
                                      pluss::RangeView<std::string_view> names = {}) const
```

## What It Does

Extracts one or more regex capture groups from the bound shelf into a new
`DataFrame` — one feature per capture group. A direct forward to
[`Shelf::extract()`](../shelf/extract.md). Requires the bound shelf to be
`Note`-kind, and `pattern` must contain at least one capture group (`(...)`), or the
call throws.

- `ShelfNoteAccessor::extract()` is a one-line forward to
  [`Shelf::extract()`](../shelf/extract.md) — identical behavior and throws.
- Auto-generated names are `match_0`, `match_1`, ... — not `group_0`/`group_1`.
- `names`'s length must exactly equal the number of capture groups, or the call
  throws.
- A non-matching row stays in the output with `NULL` in every capture-group column,
  rather than being dropped.
- A non-`Note` bound shelf throws `"Shelf::extract: expected Note payload"`.

## Parameters

**pattern** (`std::string_view`)

A regular expression containing at least one capture group. Only the parenthesized
groups become output features.

**names** (`pluss::RangeView<std::string_view>`, optional)

Feature names for the capture groups, one per group. Leave it empty to get
auto-generated names `match_0`, `match_1`, and so on; if supplied, its length must
exactly match the number of capture groups.

## Returns

`DataFrame`
    A new frame with one `Note`-kind feature per capture group. Rows where the
    pattern doesn't match stay present, with `NULL` in every capture-group column.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Extract two capture groups with explicit output feature names.

<!-- example: table/reference/shelf_note/extract_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto parts = Shelf(pluss::make_note({"A-100", "B-205", "C", "D-400"}));
  auto out = parts.nt().extract("([A-Z])-([0-9]+)", {"code", "id"});
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=================
     | code  id  
-----------------
0    | A     100 
1    | B     205 
2    | NULL  NULL
3    | D     400 
-----------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 2

Without `names`, capture groups get auto-generated column names `match_0`, `match_1`, ...

<!-- example: table/reference/shelf_note/extract_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto parts = Shelf(pluss::make_note({"A-100", "B-205", "C", "D-400"}));
  auto out2 = parts.nt().extract("([A-Z])-([0-9]+)");
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
=======================
     | group_0  group_1
-----------------------
0    | A        100    
1    | B        205    
2    | NULL     NULL   
3    | D        400    
-----------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 3

A pattern with no capture group throws.

<!-- example: table/reference/shelf_note/extract_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto parts = Shelf(pluss::make_note({"A-100", "B-205", "C", "D-400"}));
  try {
    auto bad = parts.nt().extract("[A-Z]-[0-9]+");
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::extract: pattern needs a capture group
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_note/extract_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto parts = Shelf(pluss::make_note({"A-100", "B-205", "C", "D-400"}));
  Shelf bad;
  try {
    auto out = bad.nt().extract("([A-Z])-([0-9]+)", {"code", "id"});
  } catch (const pluss::Error& e) {
    std::cout << "extract: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
extract: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::extract`](../shelf/extract.md): the direct, non-accessor form this
  method forwards to.
- [`ShelfNoteAccessor::matches`](matches.md) / [`fullmatch()`](fullmatch.md):
  boolean regex checks, when you only need a mask rather than the captured text.
- [`ShelfNoteAccessor::split`](split.md): delimiter-based decomposition instead of
  regex capture groups.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ends.html">
    <span class="label">Previous</span>
    <span class="title">ends</span>
  </a>
  <a class="next-link" href="findall.html">
    <span class="label">Next</span>
    <span class="title">findall</span>
  </a>
</div>


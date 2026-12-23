<!-- pluss-hand-authored -->

# ShelfNoteAccessor::split

[Back to ShelfNoteAccessor API Reference](../../shelf_note_accessor_api_reference)

## Signature

```cpp
DataFrame ShelfNoteAccessor::split(std::string_view delimiter,
                                    std::int64_t limit = -1,
                                    std::string prefix = "part") const

DataFrame ShelfNoteAccessor::split(std::string_view pattern,
                                    const TextOptions& options) const
```

## What It Does

Splits every cell of the bound shelf on a delimiter, expanding the result into
one output column per split position — direct forwards to
[`Shelf::split()`](../shelf/split.md). Requires the bound shelf to be
`Note`-kind. Two overloads with different delimiter semantics:

- **`split(delimiter, limit, prefix)`**: always a literal substring split
  (never regex).
- **`split(pattern, options)`**: `pattern` is literal or regex depending on
  `options.regex`; `options.limit` caps the split count, `options.prefix` names
  the columns.

Both overloads produce ragged results — a row with fewer pieces than the widest
row is `NULL` in the extra columns.

```{warning} The two overloads compute the output column count differently for invalid rows
The single-delimiter overload determines the output column count from
**every** row's underlying text — including invalid rows. The
`(pattern, options)` overload only computes each row's split for rows that are
actually valid. See [`Shelf::split()`](../shelf/split.md) Example 4 for a
side-by-side demonstration.
```

- `ShelfNoteAccessor::split()` is a one-line forward to
  [`Shelf::split()`](../shelf/split.md) — identical behavior and throws.
- An empty delimiter/pattern throws.
- `limit` caps the *number of splits*, not the *number of output columns*
  directly.
- The two overloads compute output width differently for invalid rows — see the
  warning above.
- `options.case_sensitive` has no effect on `split()`.

## Parameters

**delimiter** / **pattern** (`std::string_view`)

The literal delimiter (first overload) or literal/regex pattern (second
overload, depending on `options.regex`) to split on. Must not be empty.

**limit** (`std::int64_t`, first overload, default `-1`)

Maximum number of splits to perform; `-1` means unlimited.

**prefix** (`std::string`, first overload, default `"part"`)

Base name for the output columns: `<prefix>_0`, `<prefix>_1`, ...

**options** (`TextOptions`, second overload)

`options.regex` (default `false`): treat `pattern` as regex. `options.limit`
(default `-1`): cap the number of splits. `options.prefix` (default `"part"`):
base name for output columns.

## Returns

`DataFrame`
    A new frame with one `<prefix>_0`, `<prefix>_1`, ... feature per split
    position. Rows with fewer pieces are `NULL` in the extra columns.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A plain literal split via the accessor, no limit.

<!-- example: table/reference/shelf_note/split_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto paths = Shelf(pluss::make_note({"a/b/c", "x/y", "solo"}));
  auto out = paths.nt().split("/");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=============================
     | part_0  part_1  part_2
-----------------------------
0    | a       b       c     
1    | x       y       NULL  
2    | solo    NULL    NULL  
-----------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 2

`limit` caps the number of splits — the remainder stays joined in the last column.

<!-- example: table/reference/shelf_note/split_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto paths = Shelf(pluss::make_note({"a/b/c", "x/y", "solo"}));
  auto out2 = paths.nt().split("/", 1);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
=====================
     | part_0  part_1
---------------------
0    | a       b/c   
1    | x       y     
2    | solo    NULL  
---------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

The second overload: a regex pattern with a custom column prefix.

<!-- example: table/reference/shelf_note/split_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto rows = Shelf(pluss::make_note({"a, b,c", "x , y", "single"}));
  auto out3 = rows.nt().split(R"(\s*,\s*)", {.regex = true, .prefix = "field"});
  std::cout << out3; std::cout << "\n";
  return 0;
}
```

Output

```text
================================
     | field_0  field_1  field_2
--------------------------------
0    | a        b        c      
1    | x        y        NULL   
2    | single   NULL     NULL   
--------------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 4

A non-`Note` shelf throws.

<!-- example: table/reference/shelf_note/split_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  try {
    auto bad = numbers.nt().split("/");
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::split: expected Note payload
```
<!-- /example -->

### Example 5

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_note/split_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto paths = Shelf(pluss::make_note({"a/b/c", "x/y", "solo"}));
  Shelf bad;
  try {
    auto out = bad.nt().split("/");
  } catch (const pluss::Error& e) {
    std::cout << "split: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
split: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::split`](../shelf/split.md): the direct, non-accessor form this
  method forwards to.
- [`ShelfNoteAccessor::partition`](partition.md): a related but simpler split
  — always exactly 3 columns, first-occurrence-only.
- [`ShelfNoteAccessor::extract`](extract.md): regex capture-group extraction,
  another column-expanding method.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rstrip.html">
    <span class="label">Previous</span>
    <span class="title">rstrip</span>
  </a>
  <a class="next-link" href="starts.html">
    <span class="label">Next</span>
    <span class="title">starts</span>
  </a>
</div>


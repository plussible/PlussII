<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e0b7a23804b5 -->

# Shelf::split

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
DataFrame Shelf::split(std::string_view delimiter,
                        std::int64_t limit = -1,
                        std::string prefix = "part") const

DataFrame Shelf::split(std::string_view pattern,
                        const TextOptions& options) const
```

## What It Does

Splits every cell of a `Note` (string) shelf on a delimiter, expanding the result into
one output column per split position — column `part_0` (or `<prefix>_0`) holds each
row's first piece, `part_1` its second, and so on. Requires the shelf to be
`Note`-kind. There are two overloads with different delimiter semantics:

- **`split(delimiter, limit, prefix)`**: always a literal substring split (never
  regex), with an optional `limit` on how many splits to perform and a customizable
  column-name `prefix` (default `"part"`).
- **`split(pattern, options)`**: `pattern` is literal or regex depending on
  `options.regex`; `options.limit` caps the split count and `options.prefix` names the
  columns (the same `TextOptions` used across the string/text family — see
  [`replace()`](replace.md)).

Both overloads produce ragged results: a row with fewer pieces than the widest row is
`NULL` in the extra columns, and `limit` caps the number of splits performed (a split
of `"a/b/c"` with `limit = 1` yields two pieces, `["a", "b/c"]` — the remainder after
the capped split stays joined, it isn't dropped further).

```{warning} The two overloads compute the output column count differently for invalid rows
The single-delimiter overload (`split(delimiter, limit, prefix)`) determines the
output column count from **every** row's underlying text — including rows marked
invalid — because it works from a raw, validity-unaware split computed once over the
whole shelf. An invalid cell whose underlying stored text happens to contain many
delimiters can inflate the column count even though that row shows `NULL` in every one
of them. The `(pattern, options)` overload does not have this quirk: it only computes
each row's split (and therefore only contributes to the column count) for rows that
are actually valid. See Example 4 for a side-by-side demonstration with identical data
under both overloads.
```

- Requires the calling shelf to be `Note`-kind.
- An empty delimiter/pattern throws `"Shelf::split: delimiter cannot be empty"`.
- `limit` caps the *number of splits*, not the *number of output columns* directly —
  the capped remainder stays joined in the last piece (Example 2).
- The two overloads compute the output width differently for invalid rows — see the
  warning above and Example 4.
- `options.case_sensitive` has no effect on `split()`.

## Parameters

**delimiter** / **pattern** (`std::string_view`)

The literal delimiter (first overload) or literal/regex pattern (second overload,
depending on `options.regex`) to split on. An empty delimiter throws
`"Shelf::split: delimiter cannot be empty"`.

**limit** (`std::int64_t`, first overload, default `-1`)

Maximum number of splits to perform (producing at most `limit + 1` pieces); `-1`
means unlimited.

**prefix** (`std::string`, first overload, default `"part"`)

Base name for the output columns: `<prefix>_0`, `<prefix>_1`, ...

**options** (`TextOptions`, second overload)

`options.regex` (default `false`): treat `pattern` as regex. `options.limit`
(default `-1`): cap the number of splits. `options.prefix` (default `"part"`):
base name for output columns. `options.case_sensitive` is **not** used by
`split()`.

## Returns

`DataFrame`
    A new frame with one `<prefix>_0`, `<prefix>_1`, ... feature per split position (as
    many as the widest split needs). Rows with fewer pieces are `NULL` in the extra
    columns.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A plain literal split with no limit — the default `"part"` prefix, and a row with no delimiter at all.

<!-- example: table/reference/shelf/split_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto paths = Shelf(pluss::make_note({"a/b/c", "x/y", "solo", "z"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  std::cout << paths; std::cout << "\n";

  auto out1 = paths.split("/");
  std::cout << out1; std::cout << "\n";
  return 0;
}
```

Output

```text
0  a/b/c
1  x/y
2  solo
3  NULL
ptype: Note

=============================
     | part_0  part_1  part_2
-----------------------------
0    | a       b       c     
1    | x       y       NULL  
2    | solo    NULL    NULL  
3    | NULL    NULL    NULL  
-----------------------------
[4 cs x 3 feat]
```
<!-- /example -->

### Example 2

`limit` caps the number of splits — the remainder after the limit is reached stays joined together in the last column, not dropped.

<!-- example: table/reference/shelf/split_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto paths = Shelf(pluss::make_note({"a/b/c", "x/y", "solo", "z"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  auto out2 = paths.split("/", 1);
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
3    | NULL    NULL  
---------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 3

The second overload: a regex pattern (splitting on a comma with optional surrounding whitespace) and a custom column prefix.

<!-- example: table/reference/shelf/split_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto rows = Shelf(pluss::make_note({"a, b,c", "x , y", "single", "z"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  std::cout << rows; std::cout << "\n";

  auto out3 = rows.split(R"(\s*,\s*)", {.regex = true, .prefix = "field"});
  std::cout << out3; std::cout << "\n";
  return 0;
}
```

Output

```text
0  a, b,c
1  x , y
2  single
3  NULL
ptype: Note

================================
     | field_0  field_1  field_2
--------------------------------
0    | a        b        c      
1    | x        y        NULL   
2    | single   NULL     NULL   
3    | NULL     NULL     NULL   
--------------------------------
[4 cs x 3 feat]
```
<!-- /example -->

### Example 4

The overload difference from the warning above, made concrete: identical data, but the single-delimiter overload's column count is inflated by an invalid row's underlying text, while the `(pattern, options)` overload ignores that row entirely.

<!-- example: table/reference/shelf/split_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto mixed = Shelf(pluss::make_note({"a/b", "x", "1/2/3/4"}),
      pluss::make_series(std::vector<bool>{true, true, false}));

  auto via_overload1 = mixed.split("/");
  auto via_overload2 = mixed.split("/", TextOptions{});
  std::cout << via_overload1; std::cout << "\n";
  std::cout << via_overload2; std::cout << "\n";
  return 0;
}
```

Output

```text
=====================================
     | part_0  part_1  part_2  part_3
-------------------------------------
0    | a       b       NULL    NULL  
1    | x       NULL    NULL    NULL  
2    | NULL    NULL    NULL    NULL  
-------------------------------------
[3 cs x 4 feat]
=====================
     | part_0  part_1
---------------------
0    | a       b     
1    | x       NULL  
2    | NULL    NULL  
---------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 5

A non-`Note` shelf throws.

<!-- example: table/reference/shelf/split_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  try {
    auto bad = numbers.split("/");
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

### Example 6

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/split_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto paths = Shelf(pluss::make_note({"a/b/c", "x/y", "solo", "z"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  Shelf bad;
  try {
    auto out2 = bad.split("/", 1);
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

- [`Shelf::partition`](partition.md): a related but simpler split — always exactly 3
  columns, first-occurrence-only, empty string (not `NULL`) for a missing separator.
- [`Shelf::extract`](extract.md): regex capture-group extraction, another
  column-expanding method.
- [`Shelf::indicate`](indicate.md): another method that honors `options.prefix` for
  its output columns.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sort.html">
    <span class="label">Previous</span>
    <span class="title">sort</span>
  </a>
  <a class="next-link" href="starts.html">
    <span class="label">Next</span>
    <span class="title">starts</span>
  </a>
</div>


<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 939a8e4d6885 -->

# DataFrame::repeated

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
Shelf DataFrame::repeated() const
```

## What It Does

Flags **every** row that belongs to a group sharing the same composite key across
every feature currently on the frame — including that group's very first occurrence,
not just the ones after it. This is exactly
[`duplicated(false, false)`](duplicated.md) with its display name changed to
`"repeated"`: `repeated()` is what you reach for when you want "is this row part of a
repeated group at all," rather than "is this row a duplicate follower of an earlier
one" (which is what `duplicated()`'s default `keep_first = true` answers instead).

`repeated()` carries no feature selector of its own: it always compares whole rows
across every feature on the current frame, so narrow first with
[`features()`](features.md) — `roster.features({"student"}).repeated()` — when only
some features should form the composite key.

- `repeated()` is literally `duplicated(/*keep_first=*/false, /*keep_last=*/false)`
  under a different display name — it never has its own separate keep-policy
  parameters.
- A missing value in every feature on the current frame is itself a valid "value" for
  grouping purposes — two rows that are both missing on every feature count as
  sharing a key, same as [`duplicated()`](duplicated.md).
- `repeated()` has no feature selector of its own — narrow with
  [`features()`](features.md) first to compare on a subset of columns.

## Parameters

`None`

## Returns

`Shelf`
    A boolean `Series`, one entry per case, labeled `"repeated"`. `true` marks every
    row belonging to a key that occurs more than once anywhere in the frame; `false`
    marks a row whose key is unique.

## Practical Examples

### Example 1

Flag every row belonging to a repeated student group.

<!-- example: table/reference/dataframe/repeated_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto roster = DataFrame({
      {"student", Shelf(pluss::make_note({"Ada", "Bola", "Ada", "Chen", "Bola"}))},
  });
  std::cout << roster; std::cout << "\n";
  auto groups = roster.features({"student"}).repeated();
  std::cout << groups; std::cout << "\n";
  return 0;
}
```

Output

```text
==============
     | student
--------------
0    | Ada    
1    | Bola   
2    | Ada    
3    | Chen   
4    | Bola   
--------------
[5 cs x 1 feat]
0  true
1  true
2  true
3  false
4  true
Name: repeated, ptype: Series
```
<!-- /example -->

### Example 2

Compare against `duplicated()`'s default follower-only semantics on the same data.

<!-- example: table/reference/dataframe/repeated_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto roster = DataFrame({
      {"student", Shelf(pluss::make_note({"Ada", "Bola", "Ada", "Chen", "Bola"}))},
  });
  auto followers = roster.features({"student"}).duplicated();
  std::cout << followers; std::cout << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  true
3  false
4  true
Name: duplicated, ptype: Series
```
<!-- /example -->

### Example 3

A feature without repeated values reports no group.

<!-- example: table/reference/dataframe/repeated_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto roster = DataFrame({
      {"student", Shelf(pluss::make_note({"Ada", "Bola", "Chen"}))},
  });
  std::cout << roster.features({"student"}).repeated() << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  false
Name: repeated, ptype: Series
```
<!-- /example -->

## See Also

- [`DataFrame::duplicated`](duplicated.md): the keep-policy-driven sibling, for
  marking only the extras after (or before) the first occurrence.
- [`DataFrame::drop_duplicates`](drop_duplicates.md): removes duplicate rows outright
  instead of just flagging them.
- [`DataFrame::freq`](freq.md): counts *how many times* each composite key occurs,
  rather than flagging individual rows.
- [`DataFrame::features`](features.md): narrow the frame to the feature(s) that
  define a "group" before calling `repeated()`.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="reorder.html">
    <span class="label">Previous</span>
    <span class="title">reorder</span>
  </a>
  <a class="next-link" href="replace.html">
    <span class="label">Next</span>
    <span class="title">replace</span>
  </a>
</div>


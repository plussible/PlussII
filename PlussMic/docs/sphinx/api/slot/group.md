<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c65546efc288 -->

# Slot::group

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::SlotGroupBuilder pluss::scribble::Slot::group(const pluss::table::ShelfGroupOptions& options = {}) const
pluss::scribble::SlotGroupBuilder pluss::scribble::Slot::group(const pluss::table::ShelfGroupOptions& options, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Starts a grouped computation: call `by` with a column of keys, then ask for the statistic. Positions with equal keys form a group.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | `pluss::table::ShelfGroupOptions`, listed below. |
| `kinds` | Which cells of a mixed slot take part: `pluss::scribble::Policy::series_only` for the numbers, `pluss::scribble::Policy::note_only` for the text. A mixed slot without it is refused. The other cells are left out. |

## Options

| Field | Type | Default | Effect |
|---|---|---|---|
| `dropnull` | `bool` | `true` | False makes missing keys a group of their own. |
| `sort` | `bool` | `false` | True orders the groups by key instead of first appearance. |

## Returns

A `SlotGroupBuilder`. Its `by` method takes the keys as a `Slot` or a `pluss::table::Shelf`; the statistics then return a `pluss::scribble::Registry` with one row per group.

## Errors

Raises `pluss::Error` when the keys have another length, and when the slot was declared without a value. A mixed slot without a `Policy` is refused.

## Practical Examples

### Example 1

Name the keys with `by`, then ask for a statistic of each group.

<!-- example: scribble/reference/slot/group_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto sales = Slot(pluss::make_series({5.0, 7.0, 2.0, 4.0}));
  const auto shop = Slot(pluss::make_note({"east", "west", "east", "west"}));
  std::cout << sales.group().by(shop).sum() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
key   | Note   | 2      | [east, west]
sum   | Series | 2      | [7, 11]
========================================================================================================================
```
<!-- /example -->

### Example 2

`agg` computes several statistics at once, and `transform` gives each position its group's value.

<!-- example: scribble/reference/slot/group_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto sales = Slot(pluss::make_series({5.0, 7.0, 2.0, 4.0}));
  const auto shop = Slot(pluss::make_note({"east", "west", "east", "west"}));
  const auto table = sales.group().by(shop).agg({{"total", pluss::table::GroupOp::Sum}, {"biggest", pluss::table::GroupOp::Max}});
  std::cout << table << "\n";
  std::cout << sales.group().by(shop).transform(pluss::table::GroupOp::Mean) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=2
------------------------------------------------------------------------------------------------------------------------
track   | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
key     | Note   | 2      | [east, west]
total   | Series | 2      | [7, 11]
biggest | Series | 2      | [5, 7]
========================================================================================================================

0  3.5
1  5.5
2  3.5
3  5.5
ptype: Series
```
<!-- /example -->

### Example 3

`sort` orders the groups by key; without it they keep the order of first appearance.

<!-- example: scribble/reference/slot/group_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto sales = Slot(pluss::make_series({5.0, 7.0, 2.0}));
  const auto shop = Slot(pluss::make_note({"west", "east", "west"}));
  std::cout << sales.group().by(shop).sum() << "\n";
  pluss::table::ShelfGroupOptions options;
  options.sort = true;
  std::cout << sales.group(options).by(shop).sum() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
key   | Note   | 2      | [west, east]
sum   | Series | 2      | [7, 7]
========================================================================================================================

========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
key   | Note   | 2      | [east, west]
sum   | Series | 2      | [7, 7]
========================================================================================================================
```
<!-- /example -->

### Example 4

A missing key is left out by default; `dropnull = false` makes it a group.

<!-- example: scribble/reference/slot/group_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto sales = Slot(pluss::make_series({5.0, 7.0, 2.0}));
  const auto shop = Slot(pluss::make_note({"east", "west", "east"}), pluss::make_series({true, false, true}));
  std::cout << sales.group().by(shop).sum() << "\n";
  pluss::table::ShelfGroupOptions options;
  options.dropnull = false;
  std::cout << sales.group(options).by(shop).sum() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
key   | Note   | 1      | [east]
sum   | Series | 1      | [7]
========================================================================================================================

========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
key   | Note   | 2      | [east, NULL]
sum   | Series | 2      | [7, 7]
========================================================================================================================
```
<!-- /example -->

### Example 5

A mixed slot is grouped one kind at a time.

<!-- example: scribble/reference/slot/group_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto sales = Slot::mix({5.0, "n/a", 2.0, 4.0});
  const auto shop = Slot(pluss::make_note({"east", "west", "east", "west"}));
  std::cout << sales.group(pluss::table::ShelfGroupOptions{}, pluss::scribble::Policy::series_only).by(shop).sum() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
key   | Note   | 2      | [east, west]
sum   | Series | 2      | [7, 4]
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: the keys need one entry for each value.

<!-- example: scribble/reference/slot/group_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto sales = Slot(pluss::make_series({5.0, 7.0, 2.0, 4.0}));
  const auto shop = Slot(pluss::make_note({"east", "west", "east", "west"}));
  const auto short_key = Slot(pluss::make_note({"east"}));
  try {
    std::cout << sales.group().by(short_key).sum() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "group: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
group: ShelfGrouped: key length mismatch
```
<!-- /example -->

## See Also

- [`freq`](freq.md): count each value
- [`distinct`](distinct.md): each value once

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ge.html">
    <span class="label">Previous</span>
    <span class="title">ge</span>
  </a>
  <a class="next-link" href="gt.html">
    <span class="label">Next</span>
    <span class="title">gt</span>
  </a>
</div>

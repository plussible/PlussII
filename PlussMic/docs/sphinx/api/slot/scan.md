<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 315e4f08a3c5 -->

# Slot::scan

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::scan(pluss::table::ScanStatistic statistic, bool skip_nulls = true) const
pluss::scribble::Slot pluss::scribble::Slot::scan(pluss::table::ScanStatistic statistic, bool skip_nulls, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

A running result at every position, with the statistic passed as a value. `scan(pluss::table::ScanStatistic::Sum)` is `cumsum`, and likewise for the other three. A slot that mixes numbers with other cells is refused unless a `Policy` names the number cells.

## Parameters

| Parameter | Meaning |
|---|---|
| `statistic` | `pluss::table::ScanStatistic::Sum`, `Product`, `Minimum` or `Maximum`. |
| `skip_nulls` | As in `cumsum`: true (the default) continues after a missing position, false leaves every later position missing. |
| `kinds` | Which cells of a mixed slot take part: `pluss::scribble::Policy::series_only`, `pluss::scribble::Policy::note_only`, `pluss::scribble::Policy::timeline_only` or `pluss::scribble::Policy::duration_only`. The other cells are left out. `pluss::scribble::Policy::strict`, the behaviour without this argument, refuses a mixed slot. |

## Returns

A new `Slot` of numbers with the same length and labels.

## Errors

Raises `pluss::Error` when the slot holds text, times or durations and when the slot was declared without a value.

## Practical Examples

### Example 1

The four statistics.

<!-- example: scribble/reference/slot/scan_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.scan(pluss::table::ScanStatistic::Sum);
  std::cout << data.scan(pluss::table::ScanStatistic::Product);
  std::cout << data.scan(pluss::table::ScanStatistic::Minimum);
  std::cout << data.scan(pluss::table::ScanStatistic::Maximum);
  return 0;
}
```

Output

```text
0  3
1  4
2  8
3  9
4  14
ptype: Series
0  3
1  3
2  12
3  12
4  60
ptype: Series
0  3
1  1
2  1
3  1
4  1
ptype: Series
0  3
1  3
2  4
3  4
4  5
ptype: Series
```
<!-- /example -->

### Example 2

`skip_nulls` decides what a missing position does to the rest.

<!-- example: scribble/reference/slot/scan_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto gaps = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << gaps.scan(pluss::table::ScanStatistic::Sum);
  std::cout << gaps.scan(pluss::table::ScanStatistic::Sum, false);
  return 0;
}
```

Output

```text
0  3
1  NULL
2  7
3  8
4  NULL
ptype: Series
0  3
1  NULL
2  NULL
3  NULL
4  NULL
ptype: Series
```
<!-- /example -->

### Example 3

The statistic is a value, so a program can pick it while it runs.

<!-- example: scribble/reference/slot/scan_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  for (const auto statistic : {pluss::table::ScanStatistic::Sum, pluss::table::ScanStatistic::Maximum}) {
    std::cout << data.scan(statistic);
  }
  return 0;
}
```

Output

```text
0  3
1  4
2  8
3  9
4  14
ptype: Series
0  3
1  3
2  4
3  4
4  5
ptype: Series
```
<!-- /example -->

### Example 4

An error: text has no running result.

<!-- example: scribble/reference/slot/scan_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto words = Slot(pluss::make_note({"pear", "apple", "fig"}));
  try {
    std::cout << words.scan(pluss::table::ScanStatistic::Sum);
  } catch (const pluss::Error& e) {
    std::cout << "text: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
text: Slot::scan: every non-null cell must be numeric Series
```
<!-- /example -->

### Example 5

A mixed slot accumulates its number cells.

<!-- example: scribble/reference/slot/scan_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({3.0, "pear", 4.0, pluss::series::null, "apple", 5.0});
  std::cout << mixed.scan(pluss::table::ScanStatistic::Sum, true, pluss::scribble::Policy::series_only);
  try {
    std::cout << mixed.scan(pluss::table::ScanStatistic::Sum);
  } catch (const pluss::Error& e) {
    std::cout << "without a policy: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
0  3
1  pear
2  7
3  NULL
4  apple
5  12
ptype: Mixed (Series, Note)
without a policy: Slot::scan: every non-null cell must be numeric Series (pass pluss::scribble::Policy::series_only to use only the number cells of a mixed Slot)
```
<!-- /example -->

### Example 6

An error: a slot declared without a value has nothing to work on.

<!-- example: scribble/reference/slot/scan_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << nothing.scan(pluss::table::ScanStatistic::Sum);
  } catch (const pluss::Error& e) {
    std::cout << "scan: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
scan: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`cumsum`](cumsum.md): running sum
- [`cumprod`](cumprod.md): running product
- [`cummin`](cummin.md): running minimum
- [`cummax`](cummax.md): running maximum

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sample.html">
    <span class="label">Previous</span>
    <span class="title">sample</span>
  </a>
  <a class="next-link" href="scribbelize.html">
    <span class="label">Next</span>
    <span class="title">scribbelize</span>
  </a>
</div>

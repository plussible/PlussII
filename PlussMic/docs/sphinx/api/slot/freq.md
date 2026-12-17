<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c7977a442951 -->

# Slot::freq

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::freq(pluss::kindle::FreqOptions options = {}) const
```

## What It Does

Counts how often each value occurs and gives the counts, most frequent first. A slot carries no case labels, so the result holds the counts alone; use a `Stream` when you need each count next to its value.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | `pluss::kindle::FreqOptions`, listed below. |

## Options

| Field | Type | Default | Effect |
|---|---|---|---|
| `top` | `std::int64_t` | `0` | Keep only this many of the most frequent values; 0 keeps all. |
| `dropnull` | `bool` | `true` | False counts the missing values as a value. |

## Returns

A new `Slot` of counts.

## Errors

Raises `pluss::Error` when the slot was declared without a value.

## Practical Examples

### Example 1

Counts of every value.

<!-- example: scribble/reference/slot/freq_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  std::cout << data.freq() << "\n";
  return 0;
}
```

Output

```text
0  2
1  1
2  1
3  1
Name: freq, ptype: Series
```
<!-- /example -->

### Example 2

`top` keeps only the most frequent ones.

<!-- example: scribble/reference/slot/freq_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  pluss::kindle::FreqOptions options;
  options.top = 2;
  std::cout << data.freq(options) << "\n";
  return 0;
}
```

Output

```text
0  2
1  1
Name: freq, ptype: Series
```
<!-- /example -->

### Example 3

`dropnull = false` counts the missing values too.

<!-- example: scribble/reference/slot/freq_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << data.freq() << "\n";
  pluss::kindle::FreqOptions options;
  options.dropnull = false;
  std::cout << data.freq(options) << "\n";
  return 0;
}
```

Output

```text
0  1
1  1
2  1
Name: freq, ptype: Series

0  2
1  1
2  1
3  1
Name: freq, ptype: Series
```
<!-- /example -->

### Example 4

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/freq_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.freq() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "freq: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
freq: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`distinct`](distinct.md): the values without counts
- [`ndistinct`](ndistinct.md): how many different values
- [`mode`](mode.md): the most frequent value

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fold.html">
    <span class="label">Previous</span>
    <span class="title">fold</span>
  </a>
  <a class="next-link" href="from_shelf.html">
    <span class="label">Next</span>
    <span class="title">from_shelf</span>
  </a>
</div>

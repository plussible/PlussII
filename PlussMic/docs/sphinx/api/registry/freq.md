<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 56b55cda85f1 -->

# Registry::freq

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::freq(pluss::kindle::FreqOptions options = {}) const
```

## What It Does

Counts how often each value of each track occurs, most common first.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | How many values to keep per track and whether missing values count. |

### Frequency options tracks

| Track | Type | Default | Effect and when to change it |
|---|---|---|---|
| `top` | ``std::int64_t`` | `0` | Keep only this many of the most common values per track; 0 keeps all. |
| `dropnull` | ``bool`` | `true` | True leaves missing values out of the count. |

## Returns

A new `Registry` of counts.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

For each track, how many times each value occurs. The values themselves are the labels of each track.

<!-- example: scribble/reference/registry/freq_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Slot(pluss::make_note({"q1", "q2", "q1", "q2"}))},
      {"amt", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto counts = sales.freq();
  std::cout << counts << "\n" << counts.labels().values() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=2 to 4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
region | Series | 2      | [2, 2]
q      | Series | 2      | [2, 2]
amt    | Series | 4      | [1, 1, 1, 1]
========================================================================================================================

0  0
1  1
2  2
3  3
ptype: Series
```
<!-- /example -->

### Example 2

Only the most common value of each track.

<!-- example: scribble/reference/registry/freq_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Slot(pluss::make_note({"q1", "q2", "q1", "q2"}))},
      {"amt", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  pluss::kindle::FreqOptions options;
  options.top = 1;
  std::cout << sales.freq(options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=1
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
region | Series | 1      | [2]
q      | Series | 1      | [2]
amt    | Series | 1      | [1]
========================================================================================================================
```
<!-- /example -->

### Example 3

Missing values are left out by default.

<!-- example: scribble/reference/registry/freq_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"q", Slot(pluss::make_series({1.0, 1.0, 2.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << sales.freq() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
q     | Series | 2      | [1, 1]
========================================================================================================================
```
<!-- /example -->

### Example 4

With `dropnull` false, missing values are counted too.

<!-- example: scribble/reference/registry/freq_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"q", Slot(pluss::make_series({1.0, 1.0, 2.0}), pluss::make_series({true, false, true}))},
  });
  pluss::kindle::FreqOptions options;
  options.dropnull = false;
  std::cout << sales.freq(options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
q     | Series | 3      | [1, 1, 1]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/freq_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.freq() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "freq: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
freq: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`contingency`](contingency.md): count pairs
- [`distinct`](distinct.md): the values without counts

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fold.html">
    <span class="label">Previous</span>
    <span class="title">fold</span>
  </a>
  <a class="next-link" href="from_json.html">
    <span class="label">Next</span>
    <span class="title">from_json</span>
  </a>
</div>

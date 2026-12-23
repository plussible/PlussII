<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4c517f30150c -->

# Registry::scan

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::scan(pluss::table::ScanStatistic statistic, bool skip_nulls = true) const
pluss::scribble::Registry pluss::scribble::Registry::scan(pluss::table::ScanStatistic statistic, bool skip_nulls, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Gives a running statistic down each track. Use it to pick the statistic by value; `cumsum`, `cumprod`, `cummin` and `cummax` are the same call with the statistic fixed.

## Parameters

| Parameter | Meaning |
|---|---|
| `statistic` | `Sum`, `Product`, `Minimum` or `Maximum`: which running value to keep. |
| `skip_nulls` | True (default) leaves missing values out of the running value; false makes every state from the first missing one onward missing. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Running total down each track.

<!-- example: scribble/reference/registry/scan_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.scan(pluss::table::ScanStatistic::Sum) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 4      | [3, 4, 8, 10]
visits | Series | 4      | [10, 30, 60, 100]
========================================================================================================================
```
<!-- /example -->

### Example 2

Running product down each track.

<!-- example: scribble/reference/registry/scan_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.scan(pluss::table::ScanStatistic::Product) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 4      | [3, 3, 12, 24]
visits | Series | 4      | [10, 200, 6000, 240000]
========================================================================================================================
```
<!-- /example -->

### Example 3

Running minimum down each track.

<!-- example: scribble/reference/registry/scan_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.scan(pluss::table::ScanStatistic::Minimum) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 4      | [3, 1, 1, 1]
visits | Series | 4      | [10, 10, 10, 10]
========================================================================================================================
```
<!-- /example -->

### Example 4

Running maximum down each track.

<!-- example: scribble/reference/registry/scan_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.scan(pluss::table::ScanStatistic::Maximum) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 4      | [3, 3, 4, 4]
visits | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 5

A missing value is skipped by default.

<!-- example: scribble/reference/registry/scan_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
  });
  std::cout << data.scan(pluss::table::ScanStatistic::Sum) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
x     | Series | 4      | [3, NULL, 7, 9]
========================================================================================================================
```
<!-- /example -->

### Example 6

With `skip_nulls` false, a missing value makes the rest missing.

<!-- example: scribble/reference/registry/scan_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
  });
  std::cout << data.scan(pluss::table::ScanStatistic::Sum, false) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
x     | Series | 4      | [3, NULL, NULL, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 7

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/scan_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.scan(pluss::table::ScanStatistic::Sum) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "scan: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
scan: Registry::scan: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`cumsum`](cumsum.md): running total
- [`cumprod`](cumprod.md): running product
- [`cummin`](cummin.md): running minimum
- [`cummax`](cummax.md): running maximum

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="save_txt.html">
    <span class="label">Previous</span>
    <span class="title">save_txt</span>
  </a>
  <a class="next-link" href="scribbelize.html">
    <span class="label">Next</span>
    <span class="title">scribbelize</span>
  </a>
</div>

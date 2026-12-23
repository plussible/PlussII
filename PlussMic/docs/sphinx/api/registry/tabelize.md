<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 175953ac9903 -->

# Registry::tabelize

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::table::DataFrame pluss::scribble::Registry::tabelize() const
pluss::table::DataFrame pluss::scribble::Registry::tabelize(const pluss::kindle::TabelizePolicy& policy) const
template <typename Fill> pluss::table::DataFrame pluss::scribble::Registry::tabelize(const Fill& fill) const
pluss::table::DataFrame pluss::scribble::Registry::tabelize(const std::unordered_map<std::string, pluss::mic::FillValue>& fills) const
pluss::table::DataFrame pluss::scribble::Registry::tabelize(const pluss::mic::Policy::Ragged& policy) const
```

## What It Does

Turns the registry into a `DataFrame`, one column per track. Tracks of different lengths are padded with missing values by default; ask for `Strict` to refuse them.

## Parameters

| Parameter | Meaning |
|---|---|
| `policy` | How tracks line up: `align` (`Outer` pads to the longest, `Inner` keeps the shortest, `Strict` refuses unequal lengths), `fill` and `fill_scalar` (what pads), `fills` (per track), `anchor`, `collision` and `dtype`. A `pluss::mic::Policy::Ragged` may be given instead. |

## Returns

A `pluss::table::DataFrame`.

## Errors

Raises `pluss::Error` when the tracks differ in length and the policy does not allow padding, or when the registry was declared without a value.

## Practical Examples

### Example 1

By default tracks of different lengths are padded to the longest with missing values (`Outer`).

<!-- example: scribble/reference/registry/tabelize_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0}))},
  });
  std::cout << data.tabelize() << "\n";
  return 0;
}
```

Output

```text
====================
     | score  visits
--------------------
0    | 3      10    
1    | 1      20    
2    | 4      NULL  
3    | 2      NULL  
--------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 2

The same, asked for explicitly.

<!-- example: scribble/reference/registry/tabelize_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0}))},
  });
  pluss::kindle::TabelizePolicy policy;
  policy.align = pluss::kindle::Align::Outer;
  std::cout << data.tabelize(policy) << "\n";
  return 0;
}
```

Output

```text
====================
     | score  visits
--------------------
0    | 3      10    
1    | 1      20    
2    | 4      NULL  
3    | 2      NULL  
--------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 3

A fill value pads with that value instead.

<!-- example: scribble/reference/registry/tabelize_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0}))},
  });
  std::cout << data.tabelize(pluss::mic::FillValue(0.0)) << "\n";
  return 0;
}
```

Output

```text
====================
     | score  visits
--------------------
0    | 3      10    
1    | 1      20    
2    | 4      0     
3    | 2      0     
--------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 4

Per-track fill values.

<!-- example: scribble/reference/registry/tabelize_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0}))},
  });
  const std::unordered_map<std::string, pluss::mic::FillValue> fills = {{"visits", pluss::mic::FillValue(-1.0)}};
  std::cout << data.tabelize(fills) << "\n";
  return 0;
}
```

Output

```text
====================
     | score  visits
--------------------
0    | 3       10   
1    | 1       20   
2    | 4      -1    
3    | 2      -1    
--------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 5

A ragged policy that pads with nulls.

<!-- example: scribble/reference/registry/tabelize_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0}))},
  });
  auto policy = pluss::mic::Policy::Ragged::defaults(pluss::mic::Policy::Operation::Rectangular);
  policy.absent = pluss::mic::Policy::Absent::Null;
  std::cout << data.tabelize(policy) << "\n";
  return 0;
}
```

Output

```text
====================
     | score  visits
--------------------
0    | 3      10    
1    | 1      20    
2    | 4      NULL  
3    | 2      NULL  
--------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 6

`Inner` keeps only the states every track has.

<!-- example: scribble/reference/registry/tabelize_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0}))},
  });
  pluss::kindle::TabelizePolicy policy;
  policy.align = pluss::kindle::Align::Inner;
  std::cout << data.tabelize(policy) << "\n";
  return 0;
}
```

Output

```text
====================
     | score  visits
--------------------
0    | 3      10    
1    | 1      20    
--------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 7

Equal lengths need no padding, so the default policy works.

<!-- example: scribble/reference/registry/tabelize_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0}))},
      {"b", Slot(pluss::make_series({3.0, 4.0}))},
  });
  std::cout << data.tabelize() << "\n";
  return 0;
}
```

Output

```text
=================
     | a     b   
-----------------
0    | 1     3   
1    | 2     4   
-----------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 8

An error: `Strict` refuses tracks of different lengths.

<!-- example: scribble/reference/registry/tabelize_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0}))},
  });
  pluss::kindle::TabelizePolicy policy;
  policy.align = pluss::kindle::Align::Strict;
  try {
    std::cout << data.tabelize(policy) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tabelize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tabelize: Registry::tabelize: the tracks differ in length or labels, and padding is opt-in. Pad with nulls by tabelize({.align = Align::Outer}), with a value by adding .fill = FillPolicy::Scalar and .fill_scalar, or pass a RaggedPolicy with absent = Null or Fill
```
<!-- /example -->

### Example 9

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/tabelize_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.tabelize() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tabelize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tabelize: Registry::tabelize: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`kindelize`](kindelize.md): the way back
- [`scribbelize`](scribbelize.md): a Registry
- [`isabsent`](isabsent.md): mark the padding

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sum.html">
    <span class="label">Previous</span>
    <span class="title">sum</span>
  </a>
  <a class="next-link" href="tail.html">
    <span class="label">Next</span>
    <span class="title">tail</span>
  </a>
</div>

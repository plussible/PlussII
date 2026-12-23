<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1465810620c1 -->

# Registry::pivot_table

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::pivot_table(std::string_view label_field, std::string_view field_field, std::string_view value_field, pluss::table::DataFrame::GroupOp op = pluss::table::DataFrame::GroupOp::Mean, bool dropnull_fields = true) const
```

## What It Does

Like `pivot`, but a pair of state value and track value may repeat: the values of the pair are combined with an operation.

## Parameters

| Parameter | Meaning |
|---|---|
| `label_field` | The track whose values become the state labels. |
| `field_field` | The track whose values become the new tracks. |
| `value_field` | The track that fills the cells. |
| `op` | How repeated values are combined: `Count`, `Ndistinct`, `Sum`, `Mean` (default), `Median`, `Min`, `Max`, `Std`, `Var` or `Mode`. |
| `dropnull_fields` | True (default) leaves out states whose label or track value is missing. |

## Returns

A new `Registry`, labelled by the state values.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

A repeated pair is averaged by default. A cell no state feeds is left out of its track: `q2` has one state, labelled S.

<!-- example: scribble/reference/registry/pivot_table_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Slot(pluss::make_note({"q1", "q1", "q1", "q2"}))},
      {"amt", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.pivot_table("region", "q", "amt") << "\n";const auto wide = sales.pivot_table("region", "q", "amt");
  std::cout << wide.labels().values() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1 to 2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
q1    | Series | 2      | [15, 30]
q2    | Series | 1      | [40]
========================================================================================================================

0  N
1  S
ptype: Note
```
<!-- /example -->

### Example 2

`Sum` adds them.

<!-- example: scribble/reference/registry/pivot_table_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Slot(pluss::make_note({"q1", "q1", "q1", "q2"}))},
      {"amt", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.pivot_table("region", "q", "amt", pluss::table::GroupOp::Sum) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1 to 2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
q1    | Series | 2      | [30, 30]
q2    | Series | 1      | [40]
========================================================================================================================
```
<!-- /example -->

### Example 3

`Count` counts them.

<!-- example: scribble/reference/registry/pivot_table_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Slot(pluss::make_note({"q1", "q1", "q1", "q2"}))},
      {"amt", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.pivot_table("region", "q", "amt", pluss::table::GroupOp::Count) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1 to 2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
q1    | Series | 2      | [2, 1]
q2    | Series | 1      | [1]
========================================================================================================================
```
<!-- /example -->

### Example 4

`Max` takes the largest.

<!-- example: scribble/reference/registry/pivot_table_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Slot(pluss::make_note({"q1", "q1", "q1", "q2"}))},
      {"amt", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.pivot_table("region", "q", "amt", pluss::table::GroupOp::Max) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1 to 2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
q1    | Series | 2      | [20, 30]
q2    | Series | 1      | [40]
========================================================================================================================
```
<!-- /example -->

### Example 5

`Min` takes the smallest.

<!-- example: scribble/reference/registry/pivot_table_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Slot(pluss::make_note({"q1", "q1", "q1", "q2"}))},
      {"amt", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.pivot_table("region", "q", "amt", pluss::table::GroupOp::Min) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1 to 2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
q1    | Series | 2      | [10, 30]
q2    | Series | 1      | [40]
========================================================================================================================
```
<!-- /example -->

### Example 6

`Median` takes the middle value.

<!-- example: scribble/reference/registry/pivot_table_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Slot(pluss::make_note({"q1", "q1", "q1", "q2"}))},
      {"amt", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.pivot_table("region", "q", "amt", pluss::table::GroupOp::Median) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1 to 2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
q1    | Series | 2      | [15, 30]
q2    | Series | 1      | [40]
========================================================================================================================
```
<!-- /example -->

### Example 7

`Ndistinct` counts distinct values.

<!-- example: scribble/reference/registry/pivot_table_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Slot(pluss::make_note({"q1", "q1", "q1", "q2"}))},
      {"amt", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.pivot_table("region", "q", "amt", pluss::table::GroupOp::Ndistinct) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1 to 2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
q1    | Series | 2      | [2, 1]
q2    | Series | 1      | [1]
========================================================================================================================
```
<!-- /example -->

### Example 8

`Std` and `Var` give the spread.

<!-- example: scribble/reference/registry/pivot_table_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Slot(pluss::make_note({"q1", "q1", "q1", "q2"}))},
      {"amt", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.pivot_table("region", "q", "amt", pluss::table::GroupOp::Std) << "\n";std::cout << sales.pivot_table("region", "q", "amt", pluss::table::GroupOp::Var) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1 to 2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
q1    | Series | 2      | [7.071067812, NaN]
q2    | Series | 1      | [NaN]
========================================================================================================================

========================================================================================================================
scribble::Registry  tracks=2
states=1 to 2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
q1    | Series | 2      | [50, NaN]
q2    | Series | 1      | [NaN]
========================================================================================================================
```
<!-- /example -->

### Example 9

`Mode` takes the most common value.

<!-- example: scribble/reference/registry/pivot_table_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Slot(pluss::make_note({"q1", "q1", "q1", "q2"}))},
      {"amt", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.pivot_table("region", "q", "amt", pluss::table::GroupOp::Mode) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1 to 2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
q1    | Series | 2      | [10, 30]
q2    | Series | 1      | [40]
========================================================================================================================
```
<!-- /example -->

### Example 10

An error: a track must exist.

<!-- example: scribble/reference/registry/pivot_table_10.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Slot(pluss::make_note({"q1", "q1", "q1", "q2"}))},
      {"amt", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  try {
    std::cout << sales.pivot_table("region", "zzz", "amt") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "pivot_table: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
pivot_table: Registry::pivot_table: unknown track 'zzz'
```
<!-- /example -->

### Example 11

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/pivot_table_11.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.pivot_table("a", "b", "c") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "pivot_table: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
pivot_table: Registry::pivot_table: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`pivot`](pivot.md): one value for each pair
- [`group`](group.md): combine without spreading

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="pivot.html">
    <span class="label">Previous</span>
    <span class="title">pivot</span>
  </a>
  <a class="next-link" href="place.html">
    <span class="label">Next</span>
    <span class="title">place</span>
  </a>
</div>

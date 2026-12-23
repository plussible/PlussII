<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: db3283b6fcf0 -->

# Registry::pivot

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::pivot(std::string_view label_field, std::string_view field_field, std::string_view value_field, bool dropnull_fields = true) const
```

## What It Does

Turns the values of one track into tracks: each distinct value of `field_field` becomes a track, each distinct value of `label_field` a state, and `value_field` fills the cells. Each pair must appear once; for repeated pairs use `pivot_table`.

## Parameters

| Parameter | Meaning |
|---|---|
| `label_field` | The track whose values become the state labels. |
| `field_field` | The track whose values become the new tracks. |
| `value_field` | The track that fills the cells. |
| `dropnull_fields` | True (default) leaves out states whose label or track value is missing; false keeps them. |

## Returns

A new `Registry`, labelled by the state values.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Rows of `region`, tracks from `q`, values from `amt`.

<!-- example: scribble/reference/registry/pivot_1.cpp -->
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
  std::cout << sales.pivot("region", "q", "amt") << "\n";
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
q1    | Series | 2      | [10, 30]
q2    | Series | 2      | [20, 40]
========================================================================================================================
```
<!-- /example -->

### Example 2

The labels of the result are the state values.

<!-- example: scribble/reference/registry/pivot_2.cpp -->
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
  const auto wide = sales.pivot("region", "q", "amt");
  std::cout << wide.labels().values() << "\n";
  return 0;
}
```

Output

```text
0  N
1  S
ptype: Note
```
<!-- /example -->

### Example 3

Missing track values are dropped by default.

<!-- example: scribble/reference/registry/pivot_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "S"}))},
      {"q", Slot(pluss::make_note({"q1", "q1"}))},
      {"amt", Slot(pluss::make_series({1.0, 2.0}))},
  });
  std::cout << sales.pivot("region", "q", "amt", false) << "\n";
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
q1    | Series | 2      | [1, 2]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a track must exist.

<!-- example: scribble/reference/registry/pivot_4.cpp -->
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
  try {
    std::cout << sales.pivot("region", "zzz", "amt") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "pivot: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
pivot: Registry::pivot: unknown track 'zzz'
```
<!-- /example -->

### Example 5

An error: a repeated pair of region and quarter has no single value.

<!-- example: scribble/reference/registry/pivot_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "N"}))},
      {"q", Slot(pluss::make_note({"q1", "q1"}))},
      {"amt", Slot(pluss::make_series({1.0, 2.0}))},
  });
  try {
    std::cout << sales.pivot("region", "q", "amt") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "pivot: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
pivot: Registry::pivot: duplicate case/track pairs found; use pivot_table with an aggregation op
```
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/pivot_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.pivot("a", "b", "c") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "pivot: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
pivot: Registry::pivot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`pivot_table`](pivot_table.md): combine repeated pairs
- [`lengthen`](lengthen.md): the opposite

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="percentiles.html">
    <span class="label">Previous</span>
    <span class="title">percentiles</span>
  </a>
  <a class="next-link" href="pivot_table.html">
    <span class="label">Next</span>
    <span class="title">pivot_table</span>
  </a>
</div>

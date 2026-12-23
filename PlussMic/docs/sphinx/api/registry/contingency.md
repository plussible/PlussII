<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: db28bd7dc09a -->

# Registry::contingency

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::contingency(std::string_view row_field, std::string_view column_field) const
pluss::scribble::Registry pluss::scribble::Registry::contingency(pluss::msharp::RangeView::Of<std::string_view> row_fields, pluss::msharp::RangeView::Of<std::string_view> column_fields) const
```

## What It Does

Counts how often each pair of a state value and a column value occurs: a table of counts, one state for every state value and one track for every column value.

## Parameters

| Parameter | Meaning |
|---|---|
| `state_field / state_fields` | The track, or tracks, whose values form the states. |
| `column_field / column_fields` | The track, or tracks, whose values become the new tracks. |

## Returns

A new `Registry` of counts.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Counts of every pair of a state value and a column value.

<!-- example: scribble/reference/registry/contingency_1.cpp -->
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
  std::cout << sales.contingency("region", "q") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=2
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
region | Note   | 2      | [N, S]
q1     | Series | 2      | [1, 1]
q2     | Series | 2      | [1, 1]
========================================================================================================================
```
<!-- /example -->

### Example 2

The same with the tracks as lists.

<!-- example: scribble/reference/registry/contingency_2.cpp -->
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
  const std::vector<std::string_view> states = {"region"};
  const std::vector<std::string_view> columns = {"q"};
  std::cout << sales.contingency(states, columns) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=2
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
region | Note   | 2      | [N, S]
q1     | Series | 2      | [1, 1]
q2     | Series | 2      | [1, 1]
========================================================================================================================
```
<!-- /example -->

### Example 3

A pair that never occurs counts zero.

<!-- example: scribble/reference/registry/contingency_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "N", "S"}))},
      {"q", Slot(pluss::make_note({"q1", "q2", "q1"}))},
  });
  std::cout << sales.contingency("region", "q") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=2
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
region | Note   | 2      | [N, S]
q1     | Series | 2      | [1, 1]
q2     | Series | 2      | [1, 0]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a track must exist.

<!-- example: scribble/reference/registry/contingency_4.cpp -->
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
    std::cout << sales.contingency("region", "zzz") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "contingency: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
contingency: Registry::contingency: unknown track 'zzz'
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/contingency_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.contingency("a", "b") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "contingency: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
contingency: Registry::contingency: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`freq`](freq.md): count one track
- [`pivot_table`](pivot_table.md): combine values instead of counting

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="contains_any.html">
    <span class="label">Previous</span>
    <span class="title">contains_any</span>
  </a>
  <a class="next-link" href="copy.html">
    <span class="label">Next</span>
    <span class="title">copy</span>
  </a>
</div>

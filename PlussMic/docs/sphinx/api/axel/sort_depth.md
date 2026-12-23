<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 79c3960814b3 -->

# Axel::sort_depth

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::Axel::sort_depth(bool ascending = true, bool nulls_last = true) const
```

## What It Does

Orders the registries by their depth labels, taking each registry with its label. Without labels, the registries are ordered by their position.

## Parameters

| Parameter | Meaning |
|---|---|
| `ascending` | True (default) orders smallest first; false orders largest first. |
| `nulls_last` | True (default) puts missing labels last; false puts them first. |

## Returns

An `Axel` with the registries in label order.

## Errors

Raises `pluss::Error` when the axel was declared without a value.

## Practical Examples

### Example 1

Ascending, the default.

<!-- example: scribble/reference/axel/sort_depth_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"a", Slot(pluss::make_series({1.0}))}}),
      Registry({{"a", Slot(pluss::make_series({2.0}))}}),
      Registry({{"a", Slot(pluss::make_series({3.0}))}}),
  },
      Slot(pluss::make_note({"wed", "mon", "tue"})));
  std::cout << data.sort_depth().labels().value() << "\n";
  return 0;
}
```

Output

```text
0  mon
1  tue
2  wed
ptype: Note
```
<!-- /example -->

### Example 2

Descending.

<!-- example: scribble/reference/axel/sort_depth_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"a", Slot(pluss::make_series({1.0}))}}),
      Registry({{"a", Slot(pluss::make_series({2.0}))}}),
      Registry({{"a", Slot(pluss::make_series({3.0}))}}),
  },
      Slot(pluss::make_note({"wed", "mon", "tue"})));
  std::cout << data.sort_depth(false).labels().value() << "\n";
  return 0;
}
```

Output

```text
0  wed
1  tue
2  mon
ptype: Note
```
<!-- /example -->

### Example 3

The registries move with their labels.

<!-- example: scribble/reference/axel/sort_depth_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"a", Slot(pluss::make_series({1.0}))}}),
      Registry({{"a", Slot(pluss::make_series({2.0}))}}),
  },
      Slot(pluss::make_note({"b", "a"})));
  std::cout << data.sort_depth().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
a     | Series | 1      | [2]
========================================================================================================================
```
<!-- /example -->

### Example 4

Missing labels go last by default; `nulls_last` false puts them first.

<!-- example: scribble/reference/axel/sort_depth_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"a", Slot(pluss::make_series({1.0}))}}),
      Registry({{"a", Slot(pluss::make_series({2.0}))}}),
      Registry({{"a", Slot(pluss::make_series({3.0}))}}),
  },
      Slot(pluss::make_series({2.0, 1.0, 3.0}), pluss::make_series({true, false, true})));
  std::cout << data.sort_depth().labels().value() << "\n";
  std::cout << data.sort_depth(true, false).labels().value() << "\n";
  return 0;
}
```

Output

```text
0  2
1  3
2  NULL
ptype: Series

0  NULL
1  2
2  3
ptype: Series
```
<!-- /example -->

### Example 5

With no labels, descending reverses the registries.

<!-- example: scribble/reference/axel/sort_depth_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  std::cout << data.sort_depth(false).registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 3      | [2, 7, 1]
visits | Series | 3      | [40, 50, 60]
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/sort_depth_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.sort_depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sort_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sort_depth: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`relabel_depth`](relabel_depth.md): replace the depth labels
- [`align_depth`](align_depth.md): reorder by label
- [`label`](label.md): the accessor for the labels

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="slice.html">
    <span class="label">Previous</span>
    <span class="title">slice</span>
  </a>
  <a class="next-link" href="squeeze.html">
    <span class="label">Next</span>
    <span class="title">squeeze</span>
  </a>
</div>

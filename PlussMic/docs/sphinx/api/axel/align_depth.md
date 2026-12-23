<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: aca71eec8fc1 -->

# Axel::align_depth

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::Axel::align_depth(const pluss::scribble::Slot& labels) const
```

## What It Does

Reorders or selects the registries by their labels: the result holds one registry for each label given, in that order. A label listed twice repeats its registry.

## Parameters

| Parameter | Meaning |
|---|---|
| `labels` | The labels wanted, in the order wanted. |

## Returns

An `Axel` with the registries of the labels given, labelled by them.

## Errors

Raises `pluss::Error` when the axel has no labels, when a label is not found, and when the axel was declared without a value.

## Practical Examples

### Example 1

Put the days in a chosen order.

<!-- example: scribble/reference/axel/align_depth_1.cpp -->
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
      Registry({{"score", Slot(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Slot(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Slot(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << data.align_depth(Slot(pluss::make_note({"wed", "mon", "tue"}))).labels().value() << "\n";
  return 0;
}
```

Output

```text
0  wed
1  mon
2  tue
ptype: Note
```
<!-- /example -->

### Example 2

Keep only some days.

<!-- example: scribble/reference/axel/align_depth_2.cpp -->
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
      Registry({{"score", Slot(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Slot(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Slot(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << data.align_depth(Slot(pluss::make_note({"tue"}))).depth() << "\n";
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 3

A label listed twice repeats its registry.

<!-- example: scribble/reference/axel/align_depth_3.cpp -->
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
      Registry({{"score", Slot(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Slot(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Slot(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << data.align_depth(Slot(pluss::make_note({"mon", "mon"}))).depth() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 4

An error: a label the axel does not have.

<!-- example: scribble/reference/axel/align_depth_4.cpp -->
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
      Registry({{"score", Slot(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Slot(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Slot(pluss::make_note({"mon", "tue", "wed"})));
  try {
    std::cout << data.align_depth(Slot(pluss::make_note({"sun"}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "align_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
align_depth: Axel::align_depth: label not found '1:sun'
```
<!-- /example -->

### Example 5

An error: the axel has no labels.

<!-- example: scribble/reference/axel/align_depth_5.cpp -->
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
  try {
    std::cout << data.align_depth(Slot(pluss::make_note({"mon"}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "align_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
align_depth: Axel::align_depth: current axel has no depth labels
```
<!-- /example -->

### Example 6

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/align_depth_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Slot;

int main() {
  const Axel data;
  try {
    std::cout << data.align_depth(Slot(pluss::make_note({"mon"}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "align_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
align_depth: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`relabel_depth`](relabel_depth.md): replace the depth labels
- [`sort_depth`](sort_depth.md): order by label
- [`label`](label.md): the accessor for the labels

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="aggregate_depth.html">
    <span class="label">Previous</span>
    <span class="title">aggregate_depth</span>
  </a>
  <a class="next-link" href="bfill.html">
    <span class="label">Next</span>
    <span class="title">bfill</span>
  </a>
</div>

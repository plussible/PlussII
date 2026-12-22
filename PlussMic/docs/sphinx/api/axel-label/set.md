<!-- pluss-hand-authored -->

# AxelLabelAccessor::set

[Back to AxelLabelAccessor API Reference](../../axel_label_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::AxelLabelAccessor::set(const pluss::scribble::Slot& labels) const
```

## What It Does

Attaches depth labels, one for each registry, and returns the labelled axel. Existing labels are replaced. The labels can be text, numbers or timeline values.

## Parameters

| Parameter | Meaning |
|---|---|
| `labels` | A `Slot` with one value for each registry. |

## Returns

An `Axel` with the labels set; the registries are shared, not copied.

## Errors

Raises `pluss::Error` when the count of labels differs from the depth, and when the axel was declared without a value.

## Practical Examples

### Example 1

Text labels.

<!-- example: scribble/reference/axel_label/set_1.cpp -->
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
  std::cout << data.label().set(Slot(pluss::make_note({"mon", "tue"}))).label().values() << "\n";
  return 0;
}
```

Output

```text
0  mon
1  tue
ptype: Note
```
<!-- /example -->

### Example 2

Number labels.

<!-- example: scribble/reference/axel_label/set_2.cpp -->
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
  std::cout << data.label().set(Slot(pluss::make_series({2024.0, 2025.0}))).label().values() << "\n";
  return 0;
}
```

Output

```text
0  2024
1  2025
ptype: Series
```
<!-- /example -->

### Example 3

Timeline labels.

<!-- example: scribble/reference/axel_label/set_3.cpp -->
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
  std::cout << data.label().set(Slot(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-02-01T00:00:00Z"}))).label().values() << "\n";
  return 0;
}
```

Output

```text
0  2024-01-01
1  2024-02-01
ptype: Timeline
```
<!-- /example -->

### Example 4

Labels replace the ones already there.

<!-- example: scribble/reference/axel_label/set_4.cpp -->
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
  std::cout << data.label().set(Slot(pluss::make_note({"a", "b", "c"}))).label().values() << "\n";
  return 0;
}
```

Output

```text
0  a
1  b
2  c
ptype: Note
```
<!-- /example -->

### Example 5

An error: one label for each registry is needed.

<!-- example: scribble/reference/axel_label/set_5.cpp -->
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
    std::cout << data.label().set(Slot(pluss::make_note({"mon"}))).label().values() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "set: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
set: Axel: labels size must match depth
```
<!-- /example -->

### Example 6

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel_label/set_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Slot;

int main() {
  const Axel data;
  try {
    std::cout << data.label().set(Slot(pluss::make_note({"mon"}))).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "set: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
set: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`has`](has.md): a neighbour
- [`values`](values.md): a neighbour
- [`range`](range.md): a neighbour
- [`reset`](reset.md): a neighbour
- [`sort`](sort.md): a neighbour
- [`align`](align.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="reset.html">
    <span class="label">Previous</span>
    <span class="title">reset</span>
  </a>
  <a class="next-link" href="sort.html">
    <span class="label">Next</span>
    <span class="title">sort</span>
  </a>
</div>

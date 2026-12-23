<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: bd75a53484be -->

# Axel::label

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::AxelLabelAccessor pluss::scribble::Axel::label() const
```

## What It Does

Returns the accessor for the depth labels: the names, dates or numbers that say which registry is which. Its methods read, set, sort, align and compare the labels; see [`AxelLabelAccessor`](../../axel_label_accessor_api_reference).

## Parameters

None.

## Returns

An `AxelLabelAccessor`.

## Errors

Raises `pluss::Error` when the axel was declared without a value.

## Practical Examples

### Example 1

Without labels the accessor says so.

<!-- example: scribble/reference/axel/label_1.cpp -->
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
  std::cout << std::boolalpha << (data.label().has()) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 2

Set labels and read them.

<!-- example: scribble/reference/axel/label_2.cpp -->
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
  const auto labelled = data.label().set(Slot(pluss::make_note({"mon", "tue"})));
  std::cout << labelled.label().values() << "\n";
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

### Example 3

Look a registry up by its label afterwards.

<!-- example: scribble/reference/axel/label_3.cpp -->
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
  std::cout << data.loc("wed") << "\n";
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
score  | Series | 3      | [5, 5, 9]
visits | Series | 3      | [70, 80, 90]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/label_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.label().has() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "label: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
label: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`loc`](loc.md): read a registry by label

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="kindelize.html">
    <span class="label">Previous</span>
    <span class="title">kindelize</span>
  </a>
  <a class="next-link" href="labels.html">
    <span class="label">Next</span>
    <span class="title">labels</span>
  </a>
</div>

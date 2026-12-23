<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2f3835482880 -->

# Slot::dtype

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::dtype() const
```

## What It Does

Gives the stored type of each cell. A slot can hold different types, so the answer is one type name per cell, and a missing cell stays missing.

## Parameters

None.

## Returns

A `pluss::scribble::Slot` of type names, one for each cell.

## Errors

Raises `pluss::Error` when the slot was declared without a value.

## Practical Examples

### Example 1

Numbers report their storage type.

<!-- example: scribble/reference/slot/dtype_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.dtype() << "\n";
  const auto whole = Slot(pluss::series::arange(0, 3, pluss::ScalarType::Int64));
  std::cout << whole.dtype() << "\n";
  return 0;
}
```

Output

```text
0  float64
1  float64
2  float64
3  float64
4  float64
ptype: Note

0  int64
1  int64
2  int64
ptype: Note
```
<!-- /example -->

### Example 2

Text and times.

<!-- example: scribble/reference/slot/dtype_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.dtype() << "\n";
  const auto days = Slot(pluss::make_timeline({"2025-01-01"}));
  std::cout << days.dtype() << "\n";
  return 0;
}
```

Output

```text
0  utf8
1  utf8
2  utf8
ptype: Note

0  datetime64[ns, UTC]
ptype: Note
```
<!-- /example -->

### Example 3

A mixed slot shows where the types differ.

<!-- example: scribble/reference/slot/dtype_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, "fig"});
  std::cout << data.dtype() << "\n";
  return 0;
}
```

Output

```text
0  float64
1  utf8
ptype: Note
```
<!-- /example -->

### Example 4

A missing cell has no type.

<!-- example: scribble/reference/slot/dtype_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  std::cout << data.dtype() << "\n";
  return 0;
}
```

Output

```text
0  float64
1  NULL
2  float64
ptype: Note
```
<!-- /example -->

### Example 5

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/dtype_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.dtype() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dtype: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dtype: Slot::dtype: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ptype`](ptype.md): the family as a word
- [`astype`](astype.md): change the number type

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dropposinf.html">
    <span class="label">Previous</span>
    <span class="title">dropposinf</span>
  </a>
  <a class="next-link" href="duplicated.html">
    <span class="label">Next</span>
    <span class="title">duplicated</span>
  </a>
</div>

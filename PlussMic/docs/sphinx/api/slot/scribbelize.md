<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0208ade0864a -->

# Slot::scribbelize

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::scribbelize() const
```

## What It Does

Returns the slot itself. It exists so that generic code can ask any container for a `Slot`.

## Parameters

None.

## Returns

A `Slot`.

## Errors

Raises `pluss::Error` when the slot was declared without a value.

## Practical Examples

### Example 1

Convert numbers.

<!-- example: scribble/reference/slot/scribbelize_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.scribbelize() << "\n";
  return 0;
}
```

Output

```text
0  3
1  1
2  4
3  1
4  5
ptype: Series
```
<!-- /example -->

### Example 2

Missing values come across.

<!-- example: scribble/reference/slot/scribbelize_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  std::cout << data.scribbelize() << "\n";
  return 0;
}
```

Output

```text
0  3
1  NULL
2  4
ptype: Series
```
<!-- /example -->

### Example 3

Text.

<!-- example: scribble/reference/slot/scribbelize_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.scribbelize() << "\n";
  return 0;
}
```

Output

```text
0  fig
1  apple
2  fig
ptype: Note
```
<!-- /example -->

### Example 4

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/scribbelize_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.scribbelize() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "scribbelize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
scribbelize: Slot::scribbelize: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`tabelize`](tabelize.md): a plain column

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="scan.html">
    <span class="label">Previous</span>
    <span class="title">scan</span>
  </a>
  <a class="next-link" href="se.html">
    <span class="label">Next</span>
    <span class="title">se</span>
  </a>
</div>

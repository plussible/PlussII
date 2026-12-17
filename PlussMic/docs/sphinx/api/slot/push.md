<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 30570975a68a -->

# Slot::push

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::push(const pluss::scribble::SlotValue& value) const
```

## What It Does

Gives a copy with one value added at the end.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | The value: a one-element column or `pluss::series::null`. |

## Returns

A new `Slot`. The original is unchanged.

## Errors

Raises `pluss::Error` when the value or the slot was never set.

## Practical Examples

### Example 1

Add a number.

<!-- example: scribble/reference/slot/push_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0}));
  std::cout << data.push(pluss::make_series({3.0})) << "\n";
  return 0;
}
```

Output

```text
0  1
1  2
2  3
ptype: Series
```
<!-- /example -->

### Example 2

Add a missing value.

<!-- example: scribble/reference/slot/push_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0}));
  std::cout << data.push(pluss::series::null) << "\n";
  return 0;
}
```

Output

```text
0  1
1  2
2  NULL
ptype: Series
```
<!-- /example -->

### Example 3

A value of another kind makes the slot mixed.

<!-- example: scribble/reference/slot/push_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0}));
  std::cout << data.push(pluss::make_note({"fig"})) << "\n";
  return 0;
}
```

Output

```text
0  1
1  2
2  fig
ptype: Mixed (Series, Note)
```
<!-- /example -->

### Example 4

An error: the value was never set.

<!-- example: scribble/reference/slot/push_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0}));
  try {
    data.push(pluss::scribble::SlotValue());
  } catch (const pluss::Error& e) {
    std::cout << "push: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
push: Slot::push: the value is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`push_`](push_.md): the other form
- [`append`](append.md): join two slots

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ptype.html">
    <span class="label">Previous</span>
    <span class="title">ptype</span>
  </a>
  <a class="next-link" href="push_.html">
    <span class="label">Next</span>
    <span class="title">push_</span>
  </a>
</div>

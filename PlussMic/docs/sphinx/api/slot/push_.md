<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7fd68ae409d2 -->

# Slot::push_

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot& pluss::scribble::Slot::push_(const pluss::scribble::SlotValue& value)
```

## What It Does

Adds one value at the end of this slot.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | The value: a one-element column or `pluss::series::null`. |

## Returns

A reference to this slot.

## Errors

Raises `pluss::Error` when the value or the slot was never set.

## Practical Examples

### Example 1

Add a number.

<!-- example: scribble/reference/slot/push__1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  auto data = Slot(pluss::make_series({1.0, 2.0}));
  data.push_(pluss::make_series({3.0}));
  std::cout << data << "\n";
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

<!-- example: scribble/reference/slot/push__2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  auto data = Slot(pluss::make_series({1.0, 2.0}));
  data.push_(pluss::series::null);
  std::cout << data << "\n";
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

<!-- example: scribble/reference/slot/push__3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  auto data = Slot(pluss::make_series({1.0, 2.0}));
  data.push_(pluss::make_note({"fig"}));
  std::cout << data << "\n";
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

<!-- example: scribble/reference/slot/push__4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  auto data = Slot(pluss::make_series({1.0, 2.0}));
  try {
    data.push_(pluss::scribble::SlotValue());
  } catch (const pluss::Error& e) {
    std::cout << "push_: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
push_: Slot::push: the value is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`push`](push.md): the other form
- [`append`](append.md): join two slots

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="push.html">
    <span class="label">Previous</span>
    <span class="title">push</span>
  </a>
  <a class="next-link" href="put.html">
    <span class="label">Next</span>
    <span class="title">put</span>
  </a>
</div>

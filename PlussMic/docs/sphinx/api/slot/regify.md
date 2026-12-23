<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8d173670a596 -->

# Slot::regify

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Slot::regify(std::string_view field =
```

## What It Does

Wraps the slot as a one-column `pluss::scribble::Registry`, the starting point for adding more columns beside it.

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The column name. Empty (the default) uses `x`. |

## Returns

A `pluss::scribble::Registry`.

## Errors

Raises `pluss::Error` when the slot was declared without a value.

## Practical Examples

### Example 1

The column takes the given name.

<!-- example: scribble/reference/slot/regify_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.regify("price") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=5
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
price | Series | 5      | [3, 1, 4, ..., 5]
========================================================================================================================
```
<!-- /example -->

### Example 2

Without a name the column is called `x`.

<!-- example: scribble/reference/slot/regify_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.regify() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=5
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
x     | Series | 5      | [3, 1, 4, ..., 5]
========================================================================================================================
```
<!-- /example -->

### Example 3

Text works the same way.

<!-- example: scribble/reference/slot/regify_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.regify("fruit") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
fruit | Note  | 3      | [fig, apple, fig]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/regify_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.regify() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "regify: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
regify: Slot::regify: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`tabelize`](tabelize.md): a plain column
- [`name`](name.md): name the data

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rdiv.html">
    <span class="label">Previous</span>
    <span class="title">rdiv</span>
  </a>
  <a class="next-link" href="repeated.html">
    <span class="label">Next</span>
    <span class="title">repeated</span>
  </a>
</div>

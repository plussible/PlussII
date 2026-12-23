<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d6a35aeab606 -->

# Registry::transpose

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::transpose() const
```

## What It Does

Turns the states into tracks and the tracks into states. All tracks must hold the same kind of value, so that each new track does too.

## Parameters

None.

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the tracks hold different kinds, and when the registry was declared without a value.

## Practical Examples

### Example 1

Rows become tracks and tracks become states.

<!-- example: scribble/reference/registry/transpose_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
      {"b", Slot(pluss::make_series({4.0, 5.0, 6.0}))},
  });
  std::cout << data.transpose() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
0     | Series | 2      | [1, 4]
1     | Series | 2      | [2, 5]
2     | Series | 2      | [3, 6]
========================================================================================================================
```
<!-- /example -->

### Example 2

Transposing twice gives the original back.

<!-- example: scribble/reference/registry/transpose_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
      {"b", Slot(pluss::make_series({4.0, 5.0, 6.0}))},
  });
  std::cout << data.transpose().transpose() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
a     | Series | 3      | [1, 2, 3]
b     | Series | 3      | [4, 5, 6]
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: every track must hold the same kind.

<!-- example: scribble/reference/registry/transpose_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Kumasi", "Ho", "Wa"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  try {
    std::cout << data.transpose() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "transpose: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=5
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype                | states | preview
------------------------------------------------------------------------------------------------------------------------
0     | Mixed (Note, Series) | 3      | [Accra, 3, 10]
1     | Mixed (Note, Series) | 3      | [Tema, 1, 20]
2     | Mixed (Note, Series) | 3      | [Kumasi, 4, 30]
3     | Mixed (Note, Series) | 3      | [Ho, 1, 40]
4     | Mixed (Note, Series) | 3      | [Wa, 5, 50]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/transpose_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.transpose() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "transpose: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
transpose: Registry::transpose: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`stack`](stack.md): turn tracks into one long track
- [`unstack`](unstack.md): the reverse

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="transform.html">
    <span class="label">Previous</span>
    <span class="title">transform</span>
  </a>
  <a class="next-link" href="truediv.html">
    <span class="label">Next</span>
    <span class="title">truediv</span>
  </a>
</div>

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 33d22e3b6e35 -->

# Slot::mix

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
static pluss::scribble::Slot pluss::scribble::Slot::mix(std::initializer_list<MixValue> values)
```

## What It Does

Builds a slot from single values of possibly different kinds: plain numbers and text can be written directly.

## Parameters

| Parameter | Meaning |
|---|---|
| `values` | The cells, in order. |

## Returns

A new `Slot`.

## Errors

Raises `pluss::Error` when one of the values was never set.

## Practical Examples

### Example 1

Different kinds in one slot.

<!-- example: scribble/reference/slot/mix_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, "fig", 2.5});
  std::cout << data << "\n";
  return 0;
}
```

Output

```text
0  1.5
1  fig
2  2.5
ptype: Mixed (Series, Note)
```
<!-- /example -->

### Example 2

Count what it holds.

<!-- example: scribble/reference/slot/mix_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, "fig", 2.5});
  std::cout << data.type_counts().at("Series") << " " << data.type_counts().at("Note") << "\n";
  return 0;
}
```

Output

```text
2 1
```
<!-- /example -->

### Example 3

A missing value can be one of the cells.

<!-- example: scribble/reference/slot/mix_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, pluss::series::null, "fig"});
  std::cout << data << "\n";
  return 0;
}
```

Output

```text
0  1.5
1  NULL
2  fig
ptype: Mixed (Series, Note)
```
<!-- /example -->

### Example 4

Values of one kind give an ordinary slot.

<!-- example: scribble/reference/slot/mix_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.0, 2.0});
  std::cout << data.ptype() << "\n";
  return 0;
}
```

Output

```text
Series
```
<!-- /example -->

## See Also

- [`type_counts`](type_counts.md): how many of each kind
- [`push`](push.md): add one value

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="min.html">
    <span class="label">Previous</span>
    <span class="title">min</span>
  </a>
  <a class="next-link" href="mod.html">
    <span class="label">Next</span>
    <span class="title">mod</span>
  </a>
</div>

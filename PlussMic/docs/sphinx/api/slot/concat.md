<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5a02e4795752 -->

# Slot::concat

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::concat(const pluss::scribble::Slot& other) const
```

## What It Does

Joins another slot after this one. `append` and `concat` do the same.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | What to add at the end. |

## Returns

A new `Slot`. The original is unchanged.

## Errors

Raises `pluss::Error` when either side was declared without a value.

## Practical Examples

### Example 1

Join two, end to end.

<!-- example: scribble/reference/slot/concat_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto more = Slot(pluss::make_series({9.0, 2.0}));
  std::cout << data.concat(more) << "\n";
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
5  9
6  2
ptype: Series
```
<!-- /example -->

### Example 2

Neither original changes.

<!-- example: scribble/reference/slot/concat_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto more = Slot(pluss::make_series({9.0, 2.0}));
  const auto joined = data.concat(more);
  std::cout << data.size() << " " << more.size() << " " << joined.size() << "\n";
  return 0;
}
```

Output

```text
5 2 7
```
<!-- /example -->

### Example 3

Missing values come along.

<!-- example: scribble/reference/slot/concat_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  const auto more = Slot(pluss::make_series({9.0, 2.0}));
  std::cout << data.concat(more) << "\n";
  return 0;
}
```

Output

```text
0  3
1  NULL
2  4
3  9
4  2
ptype: Series
```
<!-- /example -->

### Example 4

A slot accepts a different kind and becomes mixed.

<!-- example: scribble/reference/slot/concat_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0}));
  const auto words = Slot(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.concat(words) << "\n";
  return 0;
}
```

Output

```text
0  1
1  fig
2  apple
3  fig
ptype: Mixed (Series, Note)
```
<!-- /example -->

### Example 5

An error: the other slot was declared without a value.

<!-- example: scribble/reference/slot/concat_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const Slot other;
  try {
    std::cout << data.concat(other) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "concat: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
concat: Slot::concat: other slot is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`push`](push.md): add one value

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="compare.html">
    <span class="label">Previous</span>
    <span class="title">compare</span>
  </a>
  <a class="next-link" href="corr.html">
    <span class="label">Next</span>
    <span class="title">corr</span>
  </a>
</div>

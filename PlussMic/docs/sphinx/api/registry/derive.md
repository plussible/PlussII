<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6cad6a3ed621 -->

# Registry::derive

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::derive(std::string_view lhs, std::string_view rhs, std::string_view op, std::string_view out_track = {}, const pluss::mic::Policy::Ragged& policy = pluss::mic::Policy::Ragged::defaults(pluss::mic::Policy::Operation::Elementwise)) const
```

## What It Does

Adds a track made from two tracks and an operator. Use it for a quick sum, ratio or comparison without building the slots yourself.

## Parameters

| Parameter | Meaning |
|---|---|
| `lhs` | The left track. |
| `rhs` | The right track. |
| `op` | One of `+ - * / % == != < <= > >=` or `add sub mul div mod eq ne lt le gt ge`. |
| `out_track` | The name of the new track; empty (default) names it after the two tracks and the operator. |
| `policy` | How tracks of different lengths line up (default: the elementwise policy, nothing dropped). |

## Returns

A new `Registry` with the new track added; the original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

A new track from two tracks and an operator; the name is chosen.

<!-- example: scribble/reference/registry/derive_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Slot(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  std::cout << data.derive("v", "w", "+", "sum") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
v     | Series | 4      | [1, 5, 9, 12]
w     | Series | 4      | [2, 4, 6, 8]
sum   | Series | 4      | [3, 9, 15, 20]
========================================================================================================================
```
<!-- /example -->

### Example 2

Without a name the track is called after the two tracks and the operator.

<!-- example: scribble/reference/registry/derive_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Slot(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  std::cout << data.derive("v", "w", "*") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
v     | Series | 4      | [1, 5, 9, 12]
w     | Series | 4      | [2, 4, 6, 8]
v*w   | Series | 4      | [2, 20, 54, 96]
========================================================================================================================
```
<!-- /example -->

### Example 3

Comparison operators make a track of true and false.

<!-- example: scribble/reference/registry/derive_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Slot(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  std::cout << data.derive("v", "w", ">", "bigger") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
v      | Series | 4      | [1, 5, 9, 12]
w      | Series | 4      | [2, 4, 6, 8]
bigger | Series | 4      | [false, true, true, true]
========================================================================================================================
```
<!-- /example -->

### Example 4

Division and remainder.

<!-- example: scribble/reference/registry/derive_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Slot(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  std::cout << data.derive("v", "w", "/", "ratio") << "\n";std::cout << data.derive("v", "w", "%", "rest") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
v     | Series | 4      | [1, 5, 9, 12]
w     | Series | 4      | [2, 4, 6, 8]
ratio | Series | 4      | [0.5, 1.25, 1.5, 1.5]
========================================================================================================================

========================================================================================================================
scribble::Registry  tracks=3
states=4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
v     | Series | 4      | [1, 5, 9, 12]
w     | Series | 4      | [2, 4, 6, 8]
rest  | Series | 4      | [1, 1, 3, 4]
========================================================================================================================
```
<!-- /example -->

### Example 5

A policy for tracks of different lengths.

<!-- example: scribble/reference/registry/derive_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"w", Slot(pluss::make_series({10.0, 20.0}))},
  });
  auto policy = pluss::mic::Policy::Ragged::defaults(pluss::mic::Policy::Operation::Elementwise);
  policy.absent = pluss::mic::Policy::Absent::Null;
  std::cout << data.derive("v", "w", "+", "sum", policy) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=2 to 4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
v     | Series | 4      | [1, 2, 3, 4]
w     | Series | 2      | [10, 20]
sum   | Series | 4      | [11, 22, NULL, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: the operator must be one that is known.

<!-- example: scribble/reference/registry/derive_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Slot(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  try {
    std::cout << data.derive("v", "w", "pow3") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "derive: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
derive: Registry::derive: unknown operator 'pow3' (use + - * / % == != < <= > >=)
```
<!-- /example -->

### Example 7

An error: both tracks must exist.

<!-- example: scribble/reference/registry/derive_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Slot(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  try {
    std::cout << data.derive("v", "zzz", "+") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "derive: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
derive: Registry::derive: unknown track 'zzz'
```
<!-- /example -->

### Example 8

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/derive_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.derive("a", "b", "+") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "derive: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
derive: Registry::derive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`assign`](assign.md): add a track you built yourself
- [`add`](add.md): arithmetic on whole registries

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="defined.html">
    <span class="label">Previous</span>
    <span class="title">defined</span>
  </a>
  <a class="next-link" href="describe.html">
    <span class="label">Next</span>
    <span class="title">describe</span>
  </a>
</div>

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a7c202a07d0b -->

# Registry::top

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::top(std::string_view field, std::int64_t n) const
pluss::scribble::Registry pluss::scribble::Registry::top(std::string_view field, std::int64_t n, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Keeps the `n` states with the largest values of one track. Every other track follows, so each state stays together.

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The track whose values decide. It must hold numbers, times or durations. |
| `n` | How many states to keep; at most the number of states. It must not be negative. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the track does not exist, when `n` is negative, and when the registry was declared without a value.

## Practical Examples

### Example 1

The two states with the largest score.

<!-- example: scribble/reference/registry/top_1.cpp -->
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
  std::cout << data.top("score", 2) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=2
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city   | Note   | 2      | [Wa, Kumasi]
score  | Series | 2      | [5, 4]
visits | Series | 2      | [50, 30]
========================================================================================================================
```
<!-- /example -->

### Example 2

Asking for more states than there are keeps every state, in order of the track.

<!-- example: scribble/reference/registry/top_2.cpp -->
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
  std::cout << data.top("score", 50) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=5
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city   | Note   | 5      | [Wa, Kumasi, Accra, ..., Ho]
score  | Series | 5      | [5, 4, 3, ..., 1]
visits | Series | 5      | [50, 30, 10, ..., 40]
========================================================================================================================
```
<!-- /example -->

### Example 3

A missing value is never among the winners.

<!-- example: scribble/reference/registry/top_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.top("score", 2) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 2      | [4, 3]
visits | Series | 2      | [30, 10]
========================================================================================================================
```
<!-- /example -->

### Example 4

On a ragged registry each track keeps those of the chosen states that it has.

<!-- example: scribble/reference/registry/top_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))},
  });
  std::cout << data.top("score", 2) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1 to 2
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 2      | [5, 4]
visits | Series | 1      | [30]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: the track must exist.

<!-- example: scribble/reference/registry/top_5.cpp -->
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
    std::cout << data.top("height", 2) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "top: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
top: Registry::top: unknown track 'height'
```
<!-- /example -->

### Example 6

An error: the count cannot be negative.

<!-- example: scribble/reference/registry/top_6.cpp -->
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
    std::cout << data.top("score", -1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "top: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
top: Registry::top: n must be >= 0
```
<!-- /example -->

### Example 7

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/top_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.top("score", 2) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "top: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
top: Registry::top: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`bottom`](bottom.md): the other end
- [`sort`](sort.md): order the whole registry
- [`head`](head.md): the first states

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="to_string.html">
    <span class="label">Previous</span>
    <span class="title">to_string</span>
  </a>
  <a class="next-link" href="tracks.html">
    <span class="label">Next</span>
    <span class="title">tracks</span>
  </a>
</div>

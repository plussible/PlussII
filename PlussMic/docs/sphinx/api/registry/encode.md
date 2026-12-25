<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7fa14370e5c2 -->

# Registry::encode

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::encode(std::string_view field, pluss::table::EncodeMode mode = pluss::table::EncodeMode::OneHot, const pluss::table::EncodeOptions& options = {}) const
```

## What It Does

Turns a track of text into numbers: one indicator track for every value (`OneHot`), or one track of value numbers (`Ordinal`).

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The track to encode. |
| `mode` | `OneHot` (default) or `Ordinal`. |
| `options` | Name prefix, whether to drop the first indicator, whether to sort the values, whether they are ordered. |

### Encode options tracks

| Track | Type | Default | Effect and when to change it |
|---|---|---|---|
| `prefix` | ``std::string`` | `""` | Put before each indicator track name; empty uses the track name and an underscore. |
| `drop_first` | ``bool`` | `false` | True leaves out the first value's indicator, which the others imply. |
| `sort_levels` | ``bool`` | `false` | True orders the values before numbering or spreading them. |
| `ordered` | ``bool`` | `false` | True marks the values as having an order. |

## Returns

A new `Registry`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

One indicator track for every value of the track.

<!-- example: scribble/reference/registry/encode_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Slot(pluss::make_note({"q1", "q2", "q1", "q2"}))},
      {"amt", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.encode("q") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=4
states=4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
region | Note   | 4      | [N, N, S, S]
q_q1   | Series | 4      | [true, false, true, false]
q_q2   | Series | 4      | [false, true, false, true]
amt    | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 2

`Ordinal` replaces the track by the number of its value.

<!-- example: scribble/reference/registry/encode_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Slot(pluss::make_note({"q1", "q2", "q1", "q2"}))},
      {"amt", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.encode("q", pluss::table::EncodeMode::Ordinal) << "\n";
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
region | Note   | 4      | [N, N, S, S]
q      | Series | 4      | [0, 1, 0, 1]
amt    | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 3

A prefix and `drop_first` keep one indicator fewer.

<!-- example: scribble/reference/registry/encode_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Slot(pluss::make_note({"q1", "q2", "q1", "q2"}))},
      {"amt", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  pluss::table::EncodeOptions options;
  options.prefix = "is";
  options.drop_first = true;
  std::cout << sales.encode("q", pluss::table::EncodeMode::OneHot, options) << "\n";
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
region | Note   | 4      | [N, N, S, S]
isq2   | Series | 4      | [false, true, false, true]
amt    | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 4

`sort_levels` numbers the values in sorted order, not first-seen order.

<!-- example: scribble/reference/registry/encode_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"q", Slot(pluss::make_note({"b", "a", "b"}))},
  });
  pluss::table::EncodeOptions options;
  options.sort_levels = true;
  std::cout << sales.encode("q", pluss::table::EncodeMode::Ordinal, options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
q     | Series | 3      | [1, 0, 1]
========================================================================================================================
```
<!-- /example -->

### Example 5

`ordered` marks the numbers as an order; the numbers shown do not change.

<!-- example: scribble/reference/registry/encode_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Slot(pluss::make_note({"q1", "q2", "q1", "q2"}))},
      {"amt", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  pluss::table::EncodeOptions options;
  options.ordered = true;
  std::cout << sales.encode("q", pluss::table::EncodeMode::Ordinal, options) << "\n";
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
region | Note   | 4      | [N, N, S, S]
q      | Series | 4      | [0, 1, 0, 1]
amt    | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: the track must exist.

<!-- example: scribble/reference/registry/encode_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Slot(pluss::make_note({"q1", "q2", "q1", "q2"}))},
      {"amt", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  try {
    std::cout << sales.encode("zzz") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "encode: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
encode: Registry::encode: unknown track 'zzz'
```
<!-- /example -->

### Example 7

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/encode_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.encode("q") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "encode: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
encode: Registry::encode: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`factor`](factor.md): the numbers and the values as two tracks
- [`bucketize`](bucketize.md): bins for numbers

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="empty.html">
    <span class="label">Previous</span>
    <span class="title">empty</span>
  </a>
  <a class="next-link" href="end.html">
    <span class="label">Next</span>
    <span class="title">end</span>
  </a>
</div>

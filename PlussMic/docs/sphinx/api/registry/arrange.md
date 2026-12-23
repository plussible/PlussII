<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 726b893183ff -->

# Registry::arrange

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::arrange(pluss::msharp::RangeView::Of<pluss::table::DataFrame::ArrangeSpec> specs) const
pluss::scribble::Registry pluss::scribble::Registry::arrange(pluss::msharp::RangeView::Of<pluss::table::DataFrame::ArrangeSpec> specs, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Registry pluss::scribble::Registry::arrange(pluss::msharp::RangeView::Of<std::string_view> fields, bool ascending = true, bool nulls_last = true) const
pluss::scribble::Registry pluss::scribble::Registry::arrange(pluss::msharp::RangeView::Of<std::string_view> fields, bool ascending, bool nulls_last, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Orders the states by one or more tracks and returns every track in the new order. Use `sort` for the same on a single track by name, or with a ragged policy.

## Parameters

| Parameter | Meaning |
|---|---|
| `specs` | One `pluss::table::DataFrame::ArrangeSpec` per ordering track: `feature` (the track), `ascending` (default true) and `nulls_last` (default true). |
| `fields` | The ordering tracks, in order of importance. |
| `ascending` | True (default) puts the smallest first. |
| `nulls_last` | True (default) puts missing values last. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- Both overloads, with one track and with several
- Ascending and descending, missing values last and first
- An unknown track and an undefined registry

### Example 1

Order every track by one track, smallest first.

<!-- example: scribble/reference/registry/arrange_1.cpp -->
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
  std::cout << data.arrange({"score"}) << "\n";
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
city   | Note   | 5      | [Tema, Ho, Accra, ..., Wa]
score  | Series | 5      | [1, 1, 3, ..., 5]
visits | Series | 5      | [20, 40, 10, ..., 50]
========================================================================================================================
```
<!-- /example -->

### Example 2

Largest first.

<!-- example: scribble/reference/registry/arrange_2.cpp -->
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
  std::cout << data.arrange({"score"}, false) << "\n";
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

Put the missing values first.

<!-- example: scribble/reference/registry/arrange_3.cpp -->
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
  std::cout << data.arrange({"score"}, true, false) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 4      | [NULL, 2, 3, 4]
visits | Series | 4      | [20, 40, 10, 30]
========================================================================================================================
```
<!-- /example -->

### Example 4

Two tracks, the second breaks ties of the first.

<!-- example: scribble/reference/registry/arrange_4.cpp -->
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
  const std::vector<pluss::table::DataFrame::ArrangeSpec> specs = {{"score", true, true}, {"visits", false, true}};
  std::cout << data.arrange(specs) << "\n";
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
city   | Note   | 5      | [Ho, Tema, Accra, ..., Wa]
score  | Series | 5      | [1, 1, 3, ..., 5]
visits | Series | 5      | [40, 20, 10, ..., 50]
========================================================================================================================
```
<!-- /example -->

### Example 5

A different direction for each track, written in the spec.

<!-- example: scribble/reference/registry/arrange_5.cpp -->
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
  const std::vector<pluss::table::DataFrame::ArrangeSpec> specs = {{"city", false, true}};
  std::cout << data.arrange(specs) << "\n";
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
city   | Note   | 5      | [Wa, Tema, Kumasi, ..., Accra]
score  | Series | 5      | [5, 1, 4, ..., 3]
visits | Series | 5      | [50, 20, 30, ..., 10]
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: the track must exist.

<!-- example: scribble/reference/registry/arrange_6.cpp -->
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
    std::cout << data.arrange({"height"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "arrange: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
arrange: Registry::arrange: unknown track 'height'
```
<!-- /example -->

### Example 7

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/arrange_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.arrange({"score"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "arrange: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
arrange: Registry::arrange: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`sort`](sort.md): a builder for orders with a ragged policy
- [`top`](top.md): the largest states
- [`bottom`](bottom.md): the smallest states

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="any.html">
    <span class="label">Previous</span>
    <span class="title">any</span>
  </a>
  <a class="next-link" href="assign.html">
    <span class="label">Next</span>
    <span class="title">assign</span>
  </a>
</div>

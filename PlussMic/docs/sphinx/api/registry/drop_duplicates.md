<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d88a6ad2ac33 -->

# Registry::drop_duplicates

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::drop_duplicates(bool keep_first = true, bool keep_last = false) const
pluss::scribble::Registry pluss::scribble::Registry::drop_duplicates(bool keep_first, bool keep_last, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Registry pluss::scribble::Registry::drop_duplicates(pluss::msharp::RangeView::Of<std::string_view> fields, bool keep_first = true, bool keep_last = false) const
pluss::scribble::Registry pluss::scribble::Registry::drop_duplicates(pluss::msharp::RangeView::Of<std::string_view> fields, bool keep_first, bool keep_last, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Removes states that repeat another state. With no tracks given, all tracks are compared.

## Parameters

| Parameter | Meaning |
|---|---|
| `fields` | The tracks to compare; without them every track. |
| `keep_first` | True (default) keeps the first of each set of equal states. |
| `keep_last` | True keeps the last. Both false drops every state that has a twin. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

A state is a duplicate when every track repeats an earlier state.

<!-- example: scribble/reference/registry/drop_duplicates_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Accra", "Ho", "Tema"}))},
      {"score", Slot(pluss::make_series({1.0, 2.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.drop_duplicates() << "\n";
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
city  | Note   | 3      | [Accra, Tema, Ho]
score | Series | 3      | [1, 2, 3]
========================================================================================================================
```
<!-- /example -->

### Example 2

Keep the last of each set of equal states instead of the first.

<!-- example: scribble/reference/registry/drop_duplicates_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Accra", "Ho", "Tema"}))},
      {"score", Slot(pluss::make_series({1.0, 2.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.drop_duplicates(false, true) << "\n";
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
city  | Note   | 3      | [Accra, Ho, Tema]
score | Series | 3      | [1, 3, 2]
========================================================================================================================
```
<!-- /example -->

### Example 3

Keep neither: drop every state that has a twin.

<!-- example: scribble/reference/registry/drop_duplicates_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Accra", "Ho", "Tema"}))},
      {"score", Slot(pluss::make_series({1.0, 2.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.drop_duplicates(false, false) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note   | 1      | [Ho]
score | Series | 1      | [3]
========================================================================================================================
```
<!-- /example -->

### Example 4

Compare on some tracks only.

<!-- example: scribble/reference/registry/drop_duplicates_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Accra", "Ho", "Tema"}))},
      {"score", Slot(pluss::make_series({1.0, 2.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.drop_duplicates(std::vector<std::string_view>{"city"}) << "\n";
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
city  | Note   | 3      | [Accra, Tema, Ho]
score | Series | 3      | [1, 2, 3]
========================================================================================================================
```
<!-- /example -->

### Example 5

A ragged registry: an absent state and a missing state are different things.

<!-- example: scribble/reference/registry/drop_duplicates_5.cpp -->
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
  std::cout << data.drop_duplicates() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3 to 5
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 5      | [3, 1, 4, ..., 5]
visits | Series | 3      | [10, 20, 30]
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: the track must exist.

<!-- example: scribble/reference/registry/drop_duplicates_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Accra", "Ho", "Tema"}))},
      {"score", Slot(pluss::make_series({1.0, 2.0, 1.0, 3.0, 2.0}))},
  });
  try {
    std::cout << data.drop_duplicates(std::vector<std::string_view>{"height"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "drop_duplicates: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
drop_duplicates: Registry::drop_duplicates: unknown track 'height'
```
<!-- /example -->

### Example 7

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/drop_duplicates_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.drop_duplicates() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "drop_duplicates: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
drop_duplicates: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`duplicated`](duplicated.md): mark them instead
- [`repeated`](repeated.md): mark every member of a repeated set

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="drop.html">
    <span class="label">Previous</span>
    <span class="title">drop</span>
  </a>
  <a class="next-link" href="dropinf.html">
    <span class="label">Next</span>
    <span class="title">dropinf</span>
  </a>
</div>

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 15dd2fbfa0d6 -->

# Registry::nt

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
RegistryNoteAccessor pluss::scribble::Registry::nt() const
```

## What It Does

Starts text processing: trimming, case, length, splitting, matching and replacing, applied to every track. Every track must hold text; select the text tracks first with `tracks` on a mixed registry. The methods of the accessor are listed in its own reference.

## Parameters

None.

## Returns

A `RegistryNoteAccessor`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Text methods work on every track, which must hold text.

<!-- example: scribble/reference/registry/nt_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({" Accra ", "tema", "Ho"}))},
      {"zone", Slot(pluss::make_note({"South", "South", "North"}))},
  });
  std::cout << data.nt().strip() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=2
states=3
------------------------------------------------------------------------------------------------------------------------
field | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note  | 3      | [Accra, tema, Ho]
zone  | Note  | 3      | [South, South, North]
========================================================================================================================
```
<!-- /example -->

### Example 2

Upper case.

<!-- example: scribble/reference/registry/nt_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({" Accra ", "tema", "Ho"}))},
      {"zone", Slot(pluss::make_note({"South", "South", "North"}))},
  });
  std::cout << data.nt().upper() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=2
states=3
------------------------------------------------------------------------------------------------------------------------
field | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note  | 3      | [ ACCRA , TEMA, HO]
zone  | Note  | 3      | [SOUTH, SOUTH, NORTH]
========================================================================================================================
```
<!-- /example -->

### Example 3

Pick the text tracks first when the registry is mixed.

<!-- example: scribble/reference/registry/nt_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({" Accra ", "tema"}))},
      {"v", Slot(pluss::make_series({1.0, 2.0}))},
  });
  std::cout << data.tracks({"city"}).nt().upper() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=1
states=2
------------------------------------------------------------------------------------------------------------------------
field | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note  | 2      | [ ACCRA , TEMA]
========================================================================================================================
```
<!-- /example -->

### Example 4

Length of each cell.

<!-- example: scribble/reference/registry/nt_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({" Accra ", "tema", "Ho"}))},
      {"zone", Slot(pluss::make_note({"South", "South", "North"}))},
  });
  std::cout << data.nt().length() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=2
states=3
------------------------------------------------------------------------------------------------------------------------
field | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Series | 3      | [7, 4, 2]
zone  | Series | 3      | [5, 5, 5]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a track that is not text.

<!-- example: scribble/reference/registry/nt_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({" Accra ", "tema"}))},
      {"v", Slot(pluss::make_series({1.0, 2.0}))},
  });
  try {
    std::cout << data.nt().upper() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nt: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nt: Slot::nt: slot kind must be Note
```
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/nt_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.nt().upper() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nt: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nt: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`tracks`](tracks.md): select tracks
- [`clean`](clean.md): tidy a text track
- [`fieldaxis`](fieldaxis.md): select the text tracks by kind

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nstate.html">
    <span class="label">Previous</span>
    <span class="title">nstate</span>
  </a>
  <a class="next-link" href="observe.html">
    <span class="label">Next</span>
    <span class="title">observe</span>
  </a>
</div>

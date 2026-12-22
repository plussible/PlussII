<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8a63e9f1be10 -->

# Axel::nt

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::AxelNoteAccessor pluss::scribble::Axel::nt() const
```

## What It Does

Returns the accessor for the text operations (case, strip, match, replace and the rest), applied to every text track of every registry. See [`AxelNoteAccessor`](../../axel_note_accessor_api_reference).

## Parameters

None.

## Returns

An `AxelNoteAccessor`.

## Errors

Raises `pluss::Error` when the axel was declared without a value. The methods of the accessor raise when a track is not text.

## Practical Examples

### Example 1

Upper case.

<!-- example: scribble/reference/axel/nt_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"city", Slot(pluss::make_note({"accra", "Tema"}))}}),
  });
  std::cout << data.nt().upper().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note  | 2      | [ACCRA, TEMA]
========================================================================================================================
```
<!-- /example -->

### Example 2

The length of each text.

<!-- example: scribble/reference/axel/nt_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"city", Slot(pluss::make_note({"accra", "Tema"}))}}),
  });
  std::cout << data.nt().length().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Series | 2      | [5, 4]
========================================================================================================================
```
<!-- /example -->

### Example 3

An axel with no registries gives an empty result.

<!-- example: scribble/reference/axel/nt_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;

int main() {
  const auto data = Axel(std::vector<Registry>{});
  std::cout << data.nt().upper().depth() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 4

An error: the tracks must be text.

<!-- example: scribble/reference/axel/nt_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  try {
    std::cout << data.nt().upper().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nt: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nt: Axel::nt: slot kind must be Note
```
<!-- /example -->

### Example 5

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/nt_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.nt().upper().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nt: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nt: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`tl`](tl.md): time features
- [`cast`](cast.md): read text as numbers

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nstates.html">
    <span class="label">Previous</span>
    <span class="title">nstates</span>
  </a>
  <a class="next-link" href="registries.html">
    <span class="label">Next</span>
    <span class="title">registries</span>
  </a>
</div>

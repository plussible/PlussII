<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2ed748794820 -->

# AxelNoteAccessor::pad

[Back to AxelNoteAccessor API Reference](../../axel_note_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::AxelNoteAccessor::pad(std::int64_t width, pluss::table::TextAlign align = pluss::table::TextAlign::Left, char fill = ' ') const
```

## What It Does

Pads every text with a fill character up to a width. Texts already that long are unchanged.

## Parameters

| Parameter | Meaning |
|---|---|
| `width` | The width to reach, in characters. |
| `align` | `Left` (default: text first, fill after), `Right` or `Center`. |
| `fill` | The padding character; default a space. |

## Returns

An `Axel` of the same depth with the text tracks replaced by the result.

## Errors

Raises `pluss::Error` when a track is not text, and when the axel was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- `Left`
- `Right`
- `Center`
- a fill character

### Example 1

Pad on the right by default.

<!-- example: scribble/reference/axel_note/pad_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"city", Slot(pluss::make_note({"Accra", "Tema", "Ho"}))}}),
  });
  std::cout << data.nt().pad(7).registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note  | 3      | [Accra  , Tema   , Ho     ]
========================================================================================================================
```
<!-- /example -->

### Example 2

Pad on the left.

<!-- example: scribble/reference/axel_note/pad_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"city", Slot(pluss::make_note({"Accra", "Tema", "Ho"}))}}),
  });
  std::cout << data.nt().pad(7, pluss::table::TextAlign::Right).registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note  | 3      | [  Accra,    Tema,      Ho]
========================================================================================================================
```
<!-- /example -->

### Example 3

Centre the text.

<!-- example: scribble/reference/axel_note/pad_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"city", Slot(pluss::make_note({"Accra", "Tema", "Ho"}))}}),
  });
  std::cout << data.nt().pad(7, pluss::table::TextAlign::Center, '*').registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note  | 3      | [*Accra*, *Tema**, **Ho***]
========================================================================================================================
```
<!-- /example -->

### Example 4

A width shorter than the text changes nothing.

<!-- example: scribble/reference/axel_note/pad_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"city", Slot(pluss::make_note({"Accra", "Tema", "Ho"}))}}),
  });
  std::cout << data.nt().pad(2).registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note  | 3      | [Accra, Tema, Ho]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a track that is not text.

<!-- example: scribble/reference/axel_note/pad_5.cpp -->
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
    std::cout << data.nt().pad(7).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "pad: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
pad: Axel::nt: slot kind must be Note
```
<!-- /example -->

### Example 6

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel_note/pad_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.nt().pad(7).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "pad: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
pad: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`strip`](strip.md): a neighbour
- [`lstrip`](lstrip.md): a neighbour
- [`rstrip`](rstrip.md): a neighbour
- [`lower`](lower.md): a neighbour
- [`upper`](upper.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="normalize.html">
    <span class="label">Previous</span>
    <span class="title">normalize</span>
  </a>
  <a class="next-link" href="replace.html">
    <span class="label">Next</span>
    <span class="title">replace</span>
  </a>
</div>

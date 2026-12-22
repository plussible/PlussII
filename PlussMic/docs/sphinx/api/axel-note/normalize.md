<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 322aeb9672fd -->

# AxelNoteAccessor::normalize

[Back to AxelNoteAccessor API Reference](../../axel_note_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::AxelNoteAccessor::normalize(pluss::table::UnicodeForm form = pluss::table::UnicodeForm::NFC) const
```

## What It Does

Rewrites every text in a Unicode normal form, so that texts that look the same compare equal.

## Parameters

| Parameter | Meaning |
|---|---|
| `form` | `NFC` (default), `NFD`, `NFKC` or `NFKD`. |

## Returns

An `Axel` of the same depth with the text tracks replaced by the result.

## Errors

Raises `pluss::Error` when a track is not text, and when the axel was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- `NFC`
- `NFD`
- `NFKC`

### Example 1

The default form, NFC.

<!-- example: scribble/reference/axel_note/normalize_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"w", Slot(pluss::make_note({"cafe\u0301"}))}}),
  });
  std::cout << data.nt().length().registry(0) << "\n";
  std::cout << data.nt().normalize().nt().length().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
w     | Series | 1      | [5]
========================================================================================================================

========================================================================================================================
scribble::Registry  tracks=1
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
w     | Series | 1      | [4]
========================================================================================================================
```
<!-- /example -->

### Example 2

NFD splits accented letters.

<!-- example: scribble/reference/axel_note/normalize_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"w", Slot(pluss::make_note({"caf\u00e9"}))}}),
  });
  std::cout << data.nt().normalize(pluss::table::UnicodeForm::NFD).nt().length().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
w     | Series | 1      | [5]
========================================================================================================================
```
<!-- /example -->

### Example 3

NFKC also folds compatibility characters.

<!-- example: scribble/reference/axel_note/normalize_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"w", Slot(pluss::make_note({"\ufb01x"}))}}),
  });
  std::cout << data.nt().normalize(pluss::table::UnicodeForm::NFKC).registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
w     | Note  | 1      | [fix]
========================================================================================================================
```
<!-- /example -->

### Example 4

Plain text is unchanged.

<!-- example: scribble/reference/axel_note/normalize_4.cpp -->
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
  std::cout << data.nt().normalize().registry(0) << "\n";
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

<!-- example: scribble/reference/axel_note/normalize_5.cpp -->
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
    std::cout << data.nt().normalize().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "normalize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
normalize: Axel::nt: slot kind must be Note
```
<!-- /example -->

### Example 6

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel_note/normalize_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.nt().normalize().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "normalize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
normalize: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`strip`](strip.md): a neighbour
- [`lstrip`](lstrip.md): a neighbour
- [`rstrip`](rstrip.md): a neighbour
- [`lower`](lower.md): a neighbour
- [`upper`](upper.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="matches.html">
    <span class="label">Previous</span>
    <span class="title">matches</span>
  </a>
  <a class="next-link" href="pad.html">
    <span class="label">Next</span>
    <span class="title">pad</span>
  </a>
</div>

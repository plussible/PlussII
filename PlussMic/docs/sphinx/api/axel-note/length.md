<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 62fb6cabbf03 -->

# AxelNoteAccessor::length

[Back to AxelNoteAccessor API Reference](../../axel_note_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::AxelNoteAccessor::length() const
```

## What It Does

Counts the characters of every text. The result tracks are numbers.

## Parameters

None.

## Returns

An `Axel` with the character counts.

## Errors

Raises `pluss::Error` when a track is not text, and when the axel was declared without a value.

## Practical Examples

### Example 1

Lengths of a few cities.

<!-- example: scribble/reference/axel_note/length_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"city", Slot(pluss::make_note({"  Accra ", "tema", "KUMASI"}))}}),
      Registry({{"city", Slot(pluss::make_note({"ho", " Tamale"}))}}),
  });
  std::cout << data.nt().length().registry(0) << "\n";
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
city  | Series | 3      | [8, 4, 6]
========================================================================================================================
```
<!-- /example -->

### Example 2

Counted in characters, not bytes.

<!-- example: scribble/reference/axel_note/length_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"word", Slot(pluss::make_note({"café", "Ho"}))}}),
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
word  | Series | 2      | [4, 2]
========================================================================================================================
```
<!-- /example -->

### Example 3

An empty text has length 0.

<!-- example: scribble/reference/axel_note/length_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"word", Slot(pluss::make_note({"", "a"}))}}),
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
word  | Series | 2      | [0, 1]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a track that is not text.

<!-- example: scribble/reference/axel_note/length_4.cpp -->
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
    std::cout << data.nt().length().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "length: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
length: Axel::nt: slot kind must be Note
```
<!-- /example -->

### Example 5

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel_note/length_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.nt().length().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "length: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
length: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`strip`](strip.md): a neighbour
- [`lstrip`](lstrip.md): a neighbour
- [`rstrip`](rstrip.md): a neighbour
- [`lower`](lower.md): a neighbour
- [`upper`](upper.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="has.html">
    <span class="label">Previous</span>
    <span class="title">has</span>
  </a>
  <a class="next-link" href="lower.html">
    <span class="label">Next</span>
    <span class="title">lower</span>
  </a>
</div>

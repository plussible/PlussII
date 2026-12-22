<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5eacbb0e84dd -->

# AxelNoteAccessor::has

[Back to AxelNoteAccessor API Reference](../../axel_note_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::AxelNoteAccessor::has(std::string_view needle, const pluss::table::TextOptions& options = {}) const
```

## What It Does

Tells, for every text, whether it contains the text given, or matches it as a regular expression.

## Parameters

| Parameter | Meaning |
|---|---|
| `needle` | The text (or pattern) to look for. |
| `options` | A `TextOptions`: `regex` (read the needle as a pattern; default false), `case_sensitive` (default true), `limit` and `prefix`, which this method does not use. |

## Returns

An `Axel` of true and false.

## Errors

Raises `pluss::Error` when a track is not text, and when the axel was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- a plain needle
- `case_sensitive` false
- `regex` true

### Example 1

A word inside the texts.

<!-- example: scribble/reference/axel_note/has_1.cpp -->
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
  std::cout << data.nt().has("em").registry(0) << "\n";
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
city  | Series | 3      | [false, true, false]
========================================================================================================================
```
<!-- /example -->

### Example 2

Case-sensitive by default.

<!-- example: scribble/reference/axel_note/has_2.cpp -->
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
  std::cout << data.nt().has("tema").registry(0) << "\n";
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
city  | Series | 3      | [false, false, false]
========================================================================================================================
```
<!-- /example -->

### Example 3

`case_sensitive` false ignores case.

<!-- example: scribble/reference/axel_note/has_3.cpp -->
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
  pluss::table::TextOptions options;
  options.case_sensitive = false;
  std::cout << data.nt().has("tema", options).registry(0) << "\n";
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
city  | Series | 3      | [false, true, false]
========================================================================================================================
```
<!-- /example -->

### Example 4

`regex` true reads the needle as a regular expression.

<!-- example: scribble/reference/axel_note/has_4.cpp -->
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
  pluss::table::TextOptions options;
  options.regex = true;
  std::cout << data.nt().has("^[AT]", options).registry(0) << "\n";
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
city  | Series | 3      | [true, true, false]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a track that is not text.

<!-- example: scribble/reference/axel_note/has_5.cpp -->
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
    std::cout << data.nt().has("a").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "has: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
has: Axel::nt: slot kind must be Note
```
<!-- /example -->

### Example 6

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel_note/has_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.nt().has("a").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "has: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
has: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`strip`](strip.md): a neighbour
- [`lstrip`](lstrip.md): a neighbour
- [`rstrip`](rstrip.md): a neighbour
- [`lower`](lower.md): a neighbour
- [`upper`](upper.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fullmatch.html">
    <span class="label">Previous</span>
    <span class="title">fullmatch</span>
  </a>
  <a class="next-link" href="length.html">
    <span class="label">Next</span>
    <span class="title">length</span>
  </a>
</div>

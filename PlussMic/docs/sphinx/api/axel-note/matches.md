<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f845c6a11d35 -->

# AxelNoteAccessor::matches

[Back to AxelNoteAccessor API Reference](../../axel_note_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::AxelNoteAccessor::matches(std::string_view pattern, bool full = false) const
```

## What It Does

Tells, for every text, whether a regular expression matches somewhere in it, or (with `full`) the whole text.

## Parameters

| Parameter | Meaning |
|---|---|
| `pattern` | A regular expression. |
| `full` | True: the whole text must match; false (default): a match anywhere is enough. |

## Returns

An `Axel` of true and false.

## Errors

Raises `pluss::Error` when a track is not text, and when the axel was declared without a value.

## Practical Examples

### Example 1

A pattern found inside.

<!-- example: scribble/reference/axel_note/matches_1.cpp -->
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
  std::cout << data.nt().matches("e.").registry(0) << "\n";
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

`full` true needs the whole text to match.

<!-- example: scribble/reference/axel_note/matches_2.cpp -->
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
  std::cout << data.nt().matches("T.*", true).registry(0) << "\n";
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

### Example 3

`full` true fails when only a part matches.

<!-- example: scribble/reference/axel_note/matches_3.cpp -->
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
  std::cout << data.nt().matches("em", true).registry(0) << "\n";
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

### Example 4

An error: a track that is not text.

<!-- example: scribble/reference/axel_note/matches_4.cpp -->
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
    std::cout << data.nt().matches("a").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "matches: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
matches: Axel::nt: slot kind must be Note
```
<!-- /example -->

### Example 5

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel_note/matches_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.nt().matches("a").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "matches: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
matches: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`strip`](strip.md): a neighbour
- [`lstrip`](lstrip.md): a neighbour
- [`rstrip`](rstrip.md): a neighbour
- [`lower`](lower.md): a neighbour
- [`upper`](upper.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lstrip.html">
    <span class="label">Previous</span>
    <span class="title">lstrip</span>
  </a>
  <a class="next-link" href="normalize.html">
    <span class="label">Next</span>
    <span class="title">normalize</span>
  </a>
</div>

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 650d2ea2d86a -->

# AxelNoteAccessor::count

[Back to AxelNoteAccessor API Reference](../../axel_note_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::AxelNoteAccessor::count(std::string_view pattern) const
pluss::scribble::Axel pluss::scribble::AxelNoteAccessor::count(std::string_view pattern, const pluss::table::TextOptions& options) const
```

## What It Does

Counts how many times the pattern occurs in every text. The result tracks are numbers.

## Parameters

| Parameter | Meaning |
|---|---|
| `pattern` | The text (or pattern) to count. |
| `options` | A `TextOptions`; `regex` and `case_sensitive` apply. |

## Returns

An `Axel` with the counts.

## Errors

Raises `pluss::Error` when a track is not text, and when the axel was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- without options
- with options

### Example 1

Occurrences of a letter.

<!-- example: scribble/reference/axel_note/count_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"w", Slot(pluss::make_note({"banana", "apple"}))}}),
  });
  std::cout << data.nt().count("a").registry(0) << "\n";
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
w     | Series | 2      | [3, 1]
========================================================================================================================
```
<!-- /example -->

### Example 2

Case-sensitive by default.

<!-- example: scribble/reference/axel_note/count_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"w", Slot(pluss::make_note({"Banana", "apple"}))}}),
  });
  std::cout << data.nt().count("a").registry(0) << "\n";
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
w     | Series | 2      | [3, 1]
========================================================================================================================
```
<!-- /example -->

### Example 3

With options: ignore case.

<!-- example: scribble/reference/axel_note/count_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"w", Slot(pluss::make_note({"Banana", "apple"}))}}),
  });
  pluss::table::TextOptions options;
  options.case_sensitive = false;
  std::cout << data.nt().count("a", options).registry(0) << "\n";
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
w     | Series | 2      | [3, 1]
========================================================================================================================
```
<!-- /example -->

### Example 4

With options: a regular expression.

<!-- example: scribble/reference/axel_note/count_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"w", Slot(pluss::make_note({"a1b22", "c3"}))}}),
  });
  pluss::table::TextOptions options;
  options.regex = true;
  std::cout << data.nt().count("[0-9]+", options).registry(0) << "\n";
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
w     | Series | 2      | [2, 1]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a track that is not text.

<!-- example: scribble/reference/axel_note/count_5.cpp -->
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
    std::cout << data.nt().count("a").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "count: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
count: Axel::nt: slot kind must be Note
```
<!-- /example -->

### Example 6

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel_note/count_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.nt().count("a").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "count: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
count: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`strip`](strip.md): a neighbour
- [`lstrip`](lstrip.md): a neighbour
- [`rstrip`](rstrip.md): a neighbour
- [`lower`](lower.md): a neighbour
- [`upper`](upper.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="chars.html">
    <span class="label">Previous</span>
    <span class="title">chars</span>
  </a>
  <a class="next-link" href="encode.html">
    <span class="label">Next</span>
    <span class="title">encode</span>
  </a>
</div>

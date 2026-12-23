<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f060cafe556f -->

# Registry::keywords

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::keywords(std::string_view field, int top_n = 10) const
```

## What It Does

Counts the words of one track of text, over all states. The result is a registry with a `fieldword` track and a `count` track.

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The track of text. |
| `top_n` | How many words to keep; default 10. Zero or less keeps every word. |

## Returns

A new `Registry` with `fieldword` and `count`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The words of the track, most common first; ties are in alphabetical order.

<!-- example: scribble/reference/registry/keywords_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"text", Slot(pluss::make_note({"Hello, World!", "hello again", "  Fine   day  "}))},
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
      {"other", Slot(pluss::make_note({"hello there", "again hello", "fine"}))},
  });
  std::cout << data.keywords("text") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=5
------------------------------------------------------------------------------------------------------------------------
track   | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
keyword | Note   | 5      | [hello, again, day, ..., world]
count   | Series | 5      | [2, 1, 1, ..., 1]
========================================================================================================================
```
<!-- /example -->

### Example 2

Only the most common two.

<!-- example: scribble/reference/registry/keywords_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"text", Slot(pluss::make_note({"Hello, World!", "hello again", "  Fine   day  "}))},
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
      {"other", Slot(pluss::make_note({"hello there", "again hello", "fine"}))},
  });
  std::cout << data.keywords("text", 2) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track   | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
keyword | Note   | 2      | [hello, again]
count   | Series | 2      | [2, 1]
========================================================================================================================
```
<!-- /example -->

### Example 3

A `top_n` of 0 keeps every word.

<!-- example: scribble/reference/registry/keywords_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"text", Slot(pluss::make_note({"Hello, World!", "hello again", "  Fine   day  "}))},
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
      {"other", Slot(pluss::make_note({"hello there", "again hello", "fine"}))},
  });
  std::cout << data.keywords("text", 0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=5
------------------------------------------------------------------------------------------------------------------------
track   | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
keyword | Note   | 5      | [hello, again, day, ..., world]
count   | Series | 5      | [2, 1, 1, ..., 1]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the track must exist.

<!-- example: scribble/reference/registry/keywords_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"text", Slot(pluss::make_note({"Hello, World!", "hello again", "  Fine   day  "}))},
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
      {"other", Slot(pluss::make_note({"hello there", "again hello", "fine"}))},
  });
  try {
    std::cout << data.keywords("zzz") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "keywords: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
keywords: Registry::keywords: unknown track 'zzz'
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/keywords_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.keywords("text") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "keywords: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
keywords: Registry::keywords: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`freq`](freq.md): count whole values
- [`tfidf`](tfidf.md): weigh words by rarity

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="join_detailed.html">
    <span class="label">Previous</span>
    <span class="title">join_detailed</span>
  </a>
  <a class="next-link" href="kindelize.html">
    <span class="label">Next</span>
    <span class="title">kindelize</span>
  </a>
</div>

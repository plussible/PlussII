<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 557f5589ac64 -->

# Registry::similarity

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::similarity(std::string_view field1, std::string_view field2, std::string_view method = "cosine") const
```

## What It Does

Compares two tracks of text state by state: 1 means the same words, 0 no word in common. The result is added as `<first>__<second>_similarity`.

## Parameters

| Parameter | Meaning |
|---|---|
| `field1` | The first track of text. |
| `field2` | The second track of text. |
| `method` | How the words are compared; only `cosine` (default). |

## Returns

A new `Registry` with the track added.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Cosine similarity of the words of two tracks, state by state.

<!-- example: scribble/reference/registry/similarity_1.cpp -->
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
  std::cout << data.similarity("text", "other") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=4
states=3
------------------------------------------------------------------------------------------------------------------------
track                  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
text                   | Note   | 3      | [Hello, World!, hello again,   Fine   day  ]
id                     | Series | 3      | [1, 2, 3]
other                  | Note   | 3      | [hello there, again hello, fine]
text__other_similarity | Series | 3      | [0.5, 1, 0.7071067812]
========================================================================================================================
```
<!-- /example -->

### Example 2

The method may be named; `cosine` is the one that exists.

<!-- example: scribble/reference/registry/similarity_2.cpp -->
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
  std::cout << data.similarity("text", "other", "cosine") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=4
states=3
------------------------------------------------------------------------------------------------------------------------
track                  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
text                   | Note   | 3      | [Hello, World!, hello again,   Fine   day  ]
id                     | Series | 3      | [1, 2, 3]
other                  | Note   | 3      | [hello there, again hello, fine]
text__other_similarity | Series | 3      | [0.5, 1, 0.7071067812]
========================================================================================================================
```
<!-- /example -->

### Example 3

The new track is named after both tracks.

<!-- example: scribble/reference/registry/similarity_3.cpp -->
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
  const auto compared = data.similarity("text", "other");
  std::cout << compared.tracks().back() << "\n";
  return 0;
}
```

Output

```text
text__other_similarity
```
<!-- /example -->

### Example 4

An error: only the cosine method exists.

<!-- example: scribble/reference/registry/similarity_4.cpp -->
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
    std::cout << data.similarity("text", "other", "jaccard") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "similarity: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
similarity: Registry::similarity currently supports only method='cosine'
```
<!-- /example -->

### Example 5

An error: the track must exist.

<!-- example: scribble/reference/registry/similarity_5.cpp -->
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
    std::cout << data.similarity("text", "zzz") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "similarity: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
similarity: Registry::similarity: unknown track 'zzz'
```
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/similarity_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.similarity("text", "other") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "similarity: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
similarity: Registry::similarity: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`tfidf`](tfidf.md): weigh words
- [`keywords`](keywords.md): count words

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="shuffle.html">
    <span class="label">Previous</span>
    <span class="title">shuffle</span>
  </a>
  <a class="next-link" href="skew.html">
    <span class="label">Next</span>
    <span class="title">skew</span>
  </a>
</div>

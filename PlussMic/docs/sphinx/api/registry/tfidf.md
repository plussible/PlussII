<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f1783dcb2c04 -->

# Registry::tfidf

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::tfidf(std::string_view field) const
```

## What It Does

Weighs the words of each state of a text track by how rare they are across all states, and adds the length of each state's weight vector as `<field>_tfidf_norm`.

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The track of text. |

## Returns

A new `Registry` with the track added.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Each state gets one number: how distinctive its words are among all states.

<!-- example: scribble/reference/registry/tfidf_1.cpp -->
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
  std::cout << data.tfidf("text") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=4
states=3
------------------------------------------------------------------------------------------------------------------------
track           | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
text            | Note   | 3      | [Hello, World!, hello again,   Fine   day  ]
id              | Series | 3      | [1, 2, 3]
other           | Note   | 3      | [hello there, again hello, fine]
text_tfidf_norm | Series | 3      | [1.063587384, 1.063587384, 1.197235853]
========================================================================================================================
```
<!-- /example -->

### Example 2

The other tracks are kept and the new track is added at the end.

<!-- example: scribble/reference/registry/tfidf_2.cpp -->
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
  const auto weighed = data.tfidf("text");
  std::cout << weighed.nfields() << "\n";
  return 0;
}
```

Output

```text
4
```
<!-- /example -->

### Example 3

Words that every state has get the lowest weight; here both states are the same.

<!-- example: scribble/reference/registry/tfidf_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({{"t", Slot(pluss::make_note({"a b", "a b"}))},
      {"id", Slot(pluss::make_series({1.0, 2.0}))},
  });
  std::cout << data.tfidf("t") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=2
------------------------------------------------------------------------------------------------------------------------
track        | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
t            | Note   | 2      | [a b, a b]
id           | Series | 2      | [1, 2]
t_tfidf_norm | Series | 2      | [0.7071067812, 0.7071067812]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the track must exist.

<!-- example: scribble/reference/registry/tfidf_4.cpp -->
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
    std::cout << data.tfidf("zzz") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tfidf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tfidf: Registry::tfidf: unknown track 'zzz'
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/tfidf_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.tfidf("text") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tfidf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tfidf: Registry::tfidf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`keywords`](keywords.md): count words
- [`similarity`](similarity.md): compare two tracks

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tally.html">
    <span class="label">Previous</span>
    <span class="title">tally</span>
  </a>
  <a class="next-link" href="title.html">
    <span class="label">Next</span>
    <span class="title">title</span>
  </a>
</div>

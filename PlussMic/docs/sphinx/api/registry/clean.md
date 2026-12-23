<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3da4d7f0c633 -->

# Registry::clean

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::clean(std::string_view field) const
```

## What It Does

Tidies one track of text: each state is cut into words, lower-cased, stripped of punctuation and joined with single spaces. Every other track is kept.

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The track to tidy. A track of numbers is first turned into text. |

## Returns

A new `Registry` with the track replaced; the original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Words are lower-cased, punctuation is dropped and spaces are single.

<!-- example: scribble/reference/registry/clean_1.cpp -->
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
  std::cout << data.clean("text") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
text  | Note   | 3      | [hello world, hello again, fine day]
id    | Series | 3      | [1, 2, 3]
other | Note   | 3      | [hello there, again hello, fine]
========================================================================================================================
```
<!-- /example -->

### Example 2

Other tracks are unchanged.

<!-- example: scribble/reference/registry/clean_2.cpp -->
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
  const auto cleaned = data.clean("text");
  std::cout << cleaned.tracks("id").size() << " " << cleaned.nfields() << "\n";
  return 0;
}
```

Output

```text
3 3
```
<!-- /example -->

### Example 3

A track of numbers is turned into text.

<!-- example: scribble/reference/registry/clean_3.cpp -->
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
  std::cout << data.clean("id") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
text  | Note  | 3      | [Hello, World!, hello again,   Fine   day  ]
id    | Note  | 3      | [1, 2, 3]
other | Note  | 3      | [hello there, again hello, fine]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the track must exist.

<!-- example: scribble/reference/registry/clean_4.cpp -->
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
    std::cout << data.clean("zzz") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "clean: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
clean: Registry::clean: unknown track 'zzz'
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/clean_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.clean("text") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "clean: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
clean: Registry::clean: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`grep`](grep.md): keep states by pattern
- [`keywords`](keywords.md): count words

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="cast.html">
    <span class="label">Previous</span>
    <span class="title">cast</span>
  </a>
  <a class="next-link" href="clear_cache.html">
    <span class="label">Next</span>
    <span class="title">clear_cache</span>
  </a>
</div>

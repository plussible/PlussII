<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 427fecd7ff1c -->

# Registry::featurize

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::featurize(std::string_view field) const
```

## What It Does

Adds two tracks that describe one track of text: `<field>_char_len`, the length of each state in characters, and `<field>_word_count`, the number of words.

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The track of text to describe. |

## Returns

A new `Registry` with the two tracks added.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Two tracks are added: the length in characters and the number of words.

<!-- example: scribble/reference/registry/featurize_1.cpp -->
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
  std::cout << data.featurize("text") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=5
states=3
------------------------------------------------------------------------------------------------------------------------
track           | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
text            | Note   | 3      | [Hello, World!, hello again,   Fine   day  ]
id              | Series | 3      | [1, 2, 3]
other           | Note   | 3      | [hello there, again hello, fine]
text_char_len   | Series | 3      | [13, 11, 14]
text_word_count | Series | 3      | [2, 2, 2]
========================================================================================================================
```
<!-- /example -->

### Example 2

The original track is kept as it is.

<!-- example: scribble/reference/registry/featurize_2.cpp -->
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
  const auto featured = data.featurize("text");
  std::cout << featured.get("text")->size() << " " << featured.nfields() << "\n";
  return 0;
}
```

Output

```text
3 5
```
<!-- /example -->

### Example 3

An error: the track must exist.

<!-- example: scribble/reference/registry/featurize_3.cpp -->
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
    std::cout << data.featurize("zzz") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "featurize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
featurize: Registry::featurize: unknown track 'zzz'
```
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/featurize_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.featurize("text") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "featurize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
featurize: Registry::featurize: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`stats`](stats.md): summaries over all states
- [`clean`](clean.md): tidy the text

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="factor.html">
    <span class="label">Previous</span>
    <span class="title">factor</span>
  </a>
  <a class="next-link" href="ffill.html">
    <span class="label">Next</span>
    <span class="title">ffill</span>
  </a>
</div>

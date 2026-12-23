<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b2a4781a7be7 -->

# Registry::grep

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::grep(std::string_view field, std::string_view pattern) const
```

## What It Does

Keeps the states whose text contains a pattern, ignoring capitals. Every track is cut to the same states.

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The track of text that is searched. |
| `pattern` | The text to look for; it is a plain piece of text, not an expression. |

## Returns

A new `Registry`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Keep the states whose text holds the pattern; capitals do not matter.

<!-- example: scribble/reference/registry/grep_1.cpp -->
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
  std::cout << data.grep("text", "HELLO") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
text  | Note   | 2      | [Hello, World!, hello again]
id    | Series | 2      | [1, 2]
other | Note   | 2      | [hello there, again hello]
========================================================================================================================
```
<!-- /example -->

### Example 2

A pattern nothing holds gives an empty registry.

<!-- example: scribble/reference/registry/grep_2.cpp -->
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
  std::cout << data.grep("text", "zzz") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=0
------------------------------------------------------------------------------------------------------------------------
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
text  | Empty | 0      | []
id    | Empty | 0      | []
other | Empty | 0      | []
========================================================================================================================
```
<!-- /example -->

### Example 3

An empty pattern holds in every state.

<!-- example: scribble/reference/registry/grep_3.cpp -->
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
  std::cout << data.grep("text", "") << "\n";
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
text  | Note   | 3      | [Hello, World!, hello again,   Fine   day  ]
id    | Series | 3      | [1, 2, 3]
other | Note   | 3      | [hello there, again hello, fine]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the track must exist.

<!-- example: scribble/reference/registry/grep_4.cpp -->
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
    std::cout << data.grep("zzz", "a") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "grep: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
grep: Registry::grep: unknown track 'zzz'
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/grep_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.grep("text", "a") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "grep: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
grep: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`query`](query.md): keep states by any test
- [`clean`](clean.md): tidy the text

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="get.html">
    <span class="label">Previous</span>
    <span class="title">get</span>
  </a>
  <a class="next-link" href="group.html">
    <span class="label">Next</span>
    <span class="title">group</span>
  </a>
</div>

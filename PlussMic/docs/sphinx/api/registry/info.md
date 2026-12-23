<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2f7777d2e098 -->

# Registry::info

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
void pluss::scribble::Registry::info() const
```

## What It Does

Prints the registry as text to standard output: its tracks, and for each its kind, element type, length and a preview. The text is the same as `std::cout << registry`.

## Parameters

None.

## Returns

Nothing; the summary goes to standard output.

## Errors

Never raises.

## Practical Examples

### Example 1

The summary: one line per track.

<!-- example: scribble/reference/registry/info_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  data.info();
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 4      | [3, 1, 4, 2]
visits | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 2

Tracks of different kinds.

<!-- example: scribble/reference/registry/info_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  data.info();
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note   | 4      | [Accra, Tema, Ho, Wa]
score | Series | 4      | [3, 1, 4, 2]
========================================================================================================================
```
<!-- /example -->

### Example 3

A registry without a value prints as undefined; nothing is raised.

<!-- example: scribble/reference/registry/info_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry data;
  data.info();
  return 0;
}
```

Output

```text
scribble::Registry <undefined>
```
<!-- /example -->

## See Also

- [`info_string`](info_string.md): the same as text
- [`show`](show.md): open the viewer

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="identity.html">
    <span class="label">Previous</span>
    <span class="title">identity</span>
  </a>
  <a class="next-link" href="info_string.html">
    <span class="label">Next</span>
    <span class="title">info_string</span>
  </a>
</div>

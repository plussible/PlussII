<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b1a2aeba4233 -->

# Registry::info_string

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
std::string pluss::scribble::Registry::info_string() const
```

## What It Does

Gives the text that `info` prints, as a string.

## Parameters

None.

## Returns

The summary as a string.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The text as a string.

<!-- example: scribble/reference/registry/info_string_1.cpp -->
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
  std::cout << data.info_string();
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

<!-- example: scribble/reference/registry/info_string_2.cpp -->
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
  std::cout << data.info_string();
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

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/info_string_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.info_string();
  } catch (const pluss::Error& e) {
    std::cout << "info_string: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
scribble::Registry <undefined>
```
<!-- /example -->

## See Also

- [`info`](info.md): print it
- [`to_string`](to_string.md): the registry as text

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="info.html">
    <span class="label">Previous</span>
    <span class="title">info</span>
  </a>
  <a class="next-link" href="insert.html">
    <span class="label">Next</span>
    <span class="title">insert</span>
  </a>
</div>

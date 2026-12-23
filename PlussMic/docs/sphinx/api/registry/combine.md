<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: bf79b3159d7a -->

# Registry::combine

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::combine(const pluss::scribble::Registry& other, std::string collision_suffix = "_right") const
pluss::scribble::Registry pluss::scribble::Registry::combine(const pluss::scribble::Registry& other, const pluss::table::DataFrame::CombineSpec& spec) const
```

## What It Does

Combines two registries track by track: this registry's tracks, then the other's, with a suffix on a clashing name.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The registry to combine with. |
| `spec` | `op` (what is combined, default the tracks), `collision_suffix` (default `_right`), `overwrite` (default true) and `cases` (which states are kept, default every one). |

## Returns

A new `Registry`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Side by side: the other registry's tracks follow; a clashing name gets the suffix.

<!-- example: scribble/reference/registry/combine_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto more = Registry({
      {"id", Slot(pluss::make_series({9.0, 9.0, 9.0, 9.0}))},
  });
  std::cout << people.combine(more) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=4
------------------------------------------------------------------------------------------------------------------------
track    | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id       | Series | 4      | [1, 2, 3, 4]
city     | Note   | 4      | [Accra, Tema, Ho, Wa]
id_right | Series | 4      | [9, 9, 9, 9]
========================================================================================================================
```
<!-- /example -->

### Example 2

Choose the suffix and the way through a spec.

<!-- example: scribble/reference/registry/combine_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto more = Registry({
      {"id", Slot(pluss::make_series({9.0, 9.0, 9.0, 9.0}))},
  });
  pluss::table::DataFrame::CombineSpec spec;
  spec.collision_suffix = "_new";
  std::cout << people.combine(more, spec) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id     | Series | 4      | [1, 2, 3, 4]
city   | Note   | 4      | [Accra, Tema, Ho, Wa]
id_new | Series | 4      | [9, 9, 9, 9]
========================================================================================================================
```
<!-- /example -->

### Example 3

A different way of combining through the spec.

<!-- example: scribble/reference/registry/combine_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto more = Registry({
      {"id", Slot(pluss::make_series({9.0, 9.0, 9.0, 9.0}))},
  });
  pluss::table::DataFrame::CombineSpec spec;
  spec.op = pluss::table::DataFrame::CombineOp::Features;
  spec.overwrite = false;
  std::cout << people.combine(more, spec) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=4
------------------------------------------------------------------------------------------------------------------------
track    | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id       | Series | 4      | [1, 2, 3, 4]
city     | Note   | 4      | [Accra, Tema, Ho, Wa]
id_right | Series | 4      | [9, 9, 9, 9]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/combine_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Registry({
      {"id", Slot(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Slot(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  Registry none;
  try {
    std::cout << none.combine(none) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "combine: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
combine: Registry::join: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`join`](join.md): match states on tracks
- [`update`](update.md): overwrite values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="clip.html">
    <span class="label">Previous</span>
    <span class="title">clip</span>
  </a>
  <a class="next-link" href="compare.html">
    <span class="label">Next</span>
    <span class="title">compare</span>
  </a>
</div>

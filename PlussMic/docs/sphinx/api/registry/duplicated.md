<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1370092b46e9 -->

# Registry::duplicated

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Registry::duplicated(bool keep_first = true, bool keep_last = false) const
pluss::scribble::Slot pluss::scribble::Registry::duplicated(bool keep_first, bool keep_last, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Marks, for every state, whether it repeats another state. The result has one true or false for each state.

## Parameters

| Parameter | Meaning |
|---|---|
| `keep_first` | True (default): the first of each set is not marked. |
| `keep_last` | True: the last of each set is not marked. Both false marks every member of a set with more than one state. |

## Returns

A `Slot` of true and false, one for each state.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Which states repeat an earlier one.

<!-- example: scribble/reference/registry/duplicated_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Accra", "Ho", "Tema"}))},
      {"score", Slot(pluss::make_series({1.0, 2.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.duplicated() << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  true
3  false
4  true
Name: duplicated, ptype: Series
```
<!-- /example -->

### Example 2

Mark the earlier ones instead.

<!-- example: scribble/reference/registry/duplicated_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Accra", "Ho", "Tema"}))},
      {"score", Slot(pluss::make_series({1.0, 2.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.duplicated(false, true) << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  false
3  false
4  false
Name: duplicated, ptype: Series
```
<!-- /example -->

### Example 3

Mark every member of a set of equal states.

<!-- example: scribble/reference/registry/duplicated_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Accra", "Ho", "Tema"}))},
      {"score", Slot(pluss::make_series({1.0, 2.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.duplicated(false, false) << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  true
3  false
4  true
Name: duplicated, ptype: Series
```
<!-- /example -->

### Example 4

Use the result to choose states.

<!-- example: scribble/reference/registry/duplicated_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Accra", "Ho", "Tema"}))},
      {"score", Slot(pluss::make_series({1.0, 2.0, 1.0, 3.0, 2.0}))},
  });
  const auto flags = data.duplicated();
  std::cout << data.filter(flags.as_series().logical_not()) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note   | 3      | [Accra, Tema, Ho]
score | Series | 3      | [1, 2, 3]
========================================================================================================================
```
<!-- /example -->

### Example 5

A ragged registry.

<!-- example: scribble/reference/registry/duplicated_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))},
  });
  std::cout << data.duplicated() << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  false
3  false
4  false
Name: duplicated, ptype: Series
```
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/duplicated_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.duplicated() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "duplicated: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
duplicated: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`drop_duplicates`](drop_duplicates.md): remove them
- [`repeated`](repeated.md): mark every member

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dtypes.html">
    <span class="label">Previous</span>
    <span class="title">dtypes</span>
  </a>
  <a class="next-link" href="empty.html">
    <span class="label">Next</span>
    <span class="title">empty</span>
  </a>
</div>

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 982310ddd311 -->

# Registry::repeated

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Registry::repeated() const
pluss::scribble::Slot pluss::scribble::Registry::repeated(const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Marks every state that has an equal state elsewhere in the registry, the first of a set included.

## Parameters

None.

## Returns

A `Slot` of true and false, one for each state.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Mark every state that has an equal state anywhere.

<!-- example: scribble/reference/registry/repeated_1.cpp -->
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
  std::cout << data.repeated() << "\n";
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
Name: repeated, ptype: Series
```
<!-- /example -->

### Example 2

No repeats, nothing marked.

<!-- example: scribble/reference/registry/repeated_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.repeated() << "\n";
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
Name: repeated, ptype: Series
```
<!-- /example -->

### Example 3

A ragged registry.

<!-- example: scribble/reference/registry/repeated_3.cpp -->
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
  std::cout << data.repeated() << "\n";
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
Name: repeated, ptype: Series
```
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/repeated_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.repeated() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "repeated: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
repeated: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`duplicated`](duplicated.md): leave one of each set unmarked
- [`drop_duplicates`](drop_duplicates.md): remove them

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="reorder.html">
    <span class="label">Previous</span>
    <span class="title">reorder</span>
  </a>
  <a class="next-link" href="replace.html">
    <span class="label">Next</span>
    <span class="title">replace</span>
  </a>
</div>

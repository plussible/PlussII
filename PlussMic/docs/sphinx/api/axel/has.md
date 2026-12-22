<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ad55d89637ea -->

# Axel::has

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
bool pluss::scribble::Axel::has(std::string_view field) const
```

## What It Does

Tells whether every registry holds a track. A track that is in some registries only is not "had" by the axel.

## Parameters

| Parameter | Meaning |
|---|---|
| `track` | The track name to look for. |

## Returns

A `bool`: true when the track is present in all the registries.

## Errors

Raises `pluss::Error` when the axel was declared without a value.

## Practical Examples

### Example 1

A track in both registries.

<!-- example: scribble/reference/axel/has_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  std::cout << std::boolalpha << (data.has("score")) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

A track that is missing.

<!-- example: scribble/reference/axel/has_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  std::cout << std::boolalpha << (data.has("price")) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 3

A track in one registry only.

<!-- example: scribble/reference/axel/has_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"a", Slot(pluss::make_series({1.0, 2.0}))}}),
      Registry({{"a", Slot(pluss::make_series({1.0, 2.0}))}, {"b", Slot(pluss::make_series({3.0, 4.0}))}}),
  });
  std::cout << std::boolalpha << (data.has("b")) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 4

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/has_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << std::boolalpha << (data.has("score")) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "has: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
has: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`tracks`](tracks.md): keep named tracks
- [`drop`](drop.md): remove tracks

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="freq.html">
    <span class="label">Previous</span>
    <span class="title">freq</span>
  </a>
  <a class="next-link" href="head.html">
    <span class="label">Next</span>
    <span class="title">head</span>
  </a>
</div>

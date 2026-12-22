<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 72eb708190e7 -->

# Axel::drop

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::Axel::drop(std::span<const std::string_view> fields) const
pluss::scribble::Axel pluss::scribble::Axel::drop(std::initializer_list<std::string_view> fields) const
template <typename NameRange> pluss::scribble::Axel pluss::scribble::Axel::drop(const NameRange& fields) const
```

## What It Does

Removes the named tracks from every registry. The braced list, a vector of strings, a span of names and any range of names are all accepted.

## Parameters

| Parameter | Meaning |
|---|---|
| `tracks` | The track names to remove. Each must exist in every registry. |

## Returns

An `Axel` without those tracks.

## Errors

Raises `pluss::Error` when a track is not in a registry, and when the axel was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- Braced list
- Vector of strings
- Span of names
- Any range of names
- Unknown track
- Undefined axel

### Example 1

A braced list.

<!-- example: scribble/reference/axel/drop_1.cpp -->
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
  std::cout << data.drop({"visits"}).registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score | Series | 3      | [3, 1, 4]
========================================================================================================================
```
<!-- /example -->

### Example 2

A vector of strings.

<!-- example: scribble/reference/axel/drop_2.cpp -->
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
  const std::vector<std::string> gone{"score"};
  std::cout << data.drop(gone).registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=3
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
visits | Series | 3      | [10, 20, 30]
========================================================================================================================
```
<!-- /example -->

### Example 3

A span of names.

<!-- example: scribble/reference/axel/drop_3.cpp -->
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
  const std::vector<std::string_view> gone{"score"};
  std::cout << data.drop(std::span<const std::string_view>(gone)).registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=3
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
visits | Series | 3      | [10, 20, 30]
========================================================================================================================
```
<!-- /example -->

### Example 4

Any range of names.

<!-- example: scribble/reference/axel/drop_4.cpp -->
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
  const std::array<std::string_view, 1> gone{"visits"};
  std::cout << data.drop(gone).registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score | Series | 3      | [3, 1, 4]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a track that is not there.

<!-- example: scribble/reference/axel/drop_5.cpp -->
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
  try {
    std::cout << data.drop({"price"}).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "drop: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
drop: Axel::drop: unknown track 'price'
```
<!-- /example -->

### Example 6

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/drop_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.drop({"score"}).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "drop: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
drop: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`tracks`](tracks.md): keep named tracks
- [`has`](has.md): whether a track is present
- [`rename`](rename.md): change track names

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dloc.html">
    <span class="label">Previous</span>
    <span class="title">dloc</span>
  </a>
  <a class="next-link" href="dropinf.html">
    <span class="label">Next</span>
    <span class="title">dropinf</span>
  </a>
</div>

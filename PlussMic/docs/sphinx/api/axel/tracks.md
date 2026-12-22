<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b6af95492a76 -->

# Axel::tracks

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::Axel::tracks(std::span<const std::string_view> keys) const
pluss::scribble::Axel pluss::scribble::Axel::tracks(std::initializer_list<std::string_view> keys) const
template <typename NameRange> pluss::scribble::Axel pluss::scribble::Axel::tracks(const NameRange& keys) const
```

## What It Does

Keeps only the named tracks in every registry, in the order given. A name cannot be empty or repeated. The tracks can be a braced list, a span of names or any range of names.

## Parameters

| Parameter | Meaning |
|---|---|
| `tracks` | The track names to keep: `std::initializer_list<std::string_view>`, `std::span<const std::string_view>` or any range of strings. Each must exist in every registry. |

## Returns

An `Axel` whose registries hold just those tracks.

## Errors

Raises `pluss::Error` when a name is empty, appears twice, or is not a track of a registry, and when the axel was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- Braced list
- Vector of names (the range overload)
- Span of names
- Unknown track
- Duplicate track
- Undefined axel

### Example 1

A braced list of track names.

<!-- example: scribble/reference/axel/tracks_1.cpp -->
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
  std::cout << data.tracks({"visits"}).registry(0) << "\n";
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

### Example 2

A vector of names, in the order wanted.

<!-- example: scribble/reference/axel/tracks_2.cpp -->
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
  const std::vector<std::string_view> wanted{"visits", "score"};
  std::cout << data.tracks(wanted).registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
visits | Series | 3      | [10, 20, 30]
score  | Series | 3      | [3, 1, 4]
========================================================================================================================
```
<!-- /example -->

### Example 3

A span of names.

<!-- example: scribble/reference/axel/tracks_3.cpp -->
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
  const std::vector<std::string_view> wanted{"score"};
  std::cout << data.tracks(std::span<const std::string_view>(wanted)).registry(0) << "\n";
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

### Example 4

An error: a track that is not there.

<!-- example: scribble/reference/axel/tracks_4.cpp -->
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
    std::cout << data.tracks({"price"}).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tracks: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tracks: Axel::tracks: unknown track 'price'
```
<!-- /example -->

### Example 5

An error: a track named twice.

<!-- example: scribble/reference/axel/tracks_5.cpp -->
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
    std::cout << data.tracks({"score", "score"}).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tracks: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tracks: Axel: duplicate field 'score'. Each name may appear only once: rename one of them, or drop the extra one.
```
<!-- /example -->

### Example 6

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/tracks_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.tracks({"score"}).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tracks: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tracks: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`drop`](drop.md): keep everything but some tracks
- [`has`](has.md): whether a track is present
- [`rename`](rename.md): change track names

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="to_string.html">
    <span class="label">Previous</span>
    <span class="title">to_string</span>
  </a>
  <a class="next-link" href="unique.html">
    <span class="label">Next</span>
    <span class="title">unique</span>
  </a>
</div>

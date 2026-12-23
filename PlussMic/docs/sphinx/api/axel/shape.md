<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 607d1b4c7311 -->

# Axel::shape

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
std::tuple<std::int64_t, std::int64_t, std::int64_t> pluss::scribble::Axel::shape() const
```

## What It Does

Gives the three extents of the stack at once: the depth, the longest state count and the largest track count. A ragged stack reports its largest extent in each direction.

## Parameters

None.

## Returns

A `std::tuple<std::int64_t, std::int64_t, std::int64_t>` of depth, `maxstates()` and `maxfields()`.

## Errors

Raises `pluss::Error` when the axel was declared without a value.

## Practical Examples

### Example 1

A two-date axel.

<!-- example: scribble/reference/axel/shape_1.cpp -->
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
  const auto [depth, states, fields] = data.shape();
  std::cout << depth << " " << states << " " << fields << "\n";
  return 0;
}
```

Output

```text
2 3 2
```
<!-- /example -->

### Example 2

Registries of different sizes.

<!-- example: scribble/reference/axel/shape_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0}))}}),
  });
  const auto [depth, states, fields] = data.shape();
  std::cout << depth << " " << states << " " << fields << "\n";
  return 0;
}
```

Output

```text
2 3 2
```
<!-- /example -->

### Example 3

An axel with no registries.

<!-- example: scribble/reference/axel/shape_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;

int main() {
  const auto data = Axel(std::vector<Registry>{});
  const auto [depth, states, fields] = data.shape();
  std::cout << depth << " " << states << " " << fields << "\n";
  return 0;
}
```

Output

```text
0 0 0
```
<!-- /example -->

### Example 4

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/shape_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    const auto [depth, states, fields] = data.shape();
    std::cout << depth << " " << states << " " << fields << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "shape: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shape: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`depth`](depth.md): a related count
- [`nfields`](nfields.md): a related count
- [`nstates`](nstates.md): a related count
- [`minfields`](minfields.md): a related count

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="save.html">
    <span class="label">Previous</span>
    <span class="title">save</span>
  </a>
  <a class="next-link" href="show.html">
    <span class="label">Next</span>
    <span class="title">show</span>
  </a>
</div>

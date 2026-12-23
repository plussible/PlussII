<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0155eb151e36 -->

# Axel::minstates

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
std::int64_t pluss::scribble::Axel::minstates() const
```

## What It Does

The shortest state count found in any registry of the stack, counting every track of every registry.

## Parameters

None.

## Returns

An `int64_t`: the smallest state count, 0 for an axel with no registries.

## Errors

Raises `pluss::Error` when the axel was declared without a value.

## Practical Examples

### Example 1

A two-date axel.

<!-- example: scribble/reference/axel/minstates_1.cpp -->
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
  std::cout << data.minstates() << "\n";
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 2

Registries of different sizes.

<!-- example: scribble/reference/axel/minstates_2.cpp -->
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
  std::cout << data.minstates() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 3

An axel with no registries.

<!-- example: scribble/reference/axel/minstates_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;

int main() {
  const auto data = Axel(std::vector<Registry>{});
  std::cout << data.minstates() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 4

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/minstates_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.minstates() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "minstates: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
minstates: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`depth`](depth.md): a related count
- [`nfields`](nfields.md): a related count
- [`nstates`](nstates.md): a related count
- [`shape`](shape.md): a related count

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="minfields.html">
    <span class="label">Previous</span>
    <span class="title">minfields</span>
  </a>
  <a class="next-link" href="ndistinct.html">
    <span class="label">Next</span>
    <span class="title">ndistinct</span>
  </a>
</div>

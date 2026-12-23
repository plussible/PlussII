<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7cba43312a0e -->

# Axel::nstates

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
std::int64_t pluss::scribble::Axel::nstates() const
```

## What It Does

Counts the states every registry holds. It asks for a stack whose registries agree on the count; [`minstates`](minstates.md) and [`maxstates`](maxstates.md) answer for a ragged stack.

## Parameters

None.

## Returns

An `int64_t`: the common number of states, 0 for an axel with no registries.

## Errors

Raises `pluss::Error` when the registries have different state counts, and when the axel was declared without a value.

## Practical Examples

### Example 1

A two-date axel.

<!-- example: scribble/reference/axel/nstates_1.cpp -->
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
  std::cout << data.nstates() << "\n";
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 2

An error: the registries differ, so there is no single answer.

<!-- example: scribble/reference/axel/nstates_2.cpp -->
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
  try {
    std::cout << data.nstates() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nstates: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nstates: Axel::nstates: registries have different state counts; use minstates()/maxstates()
```
<!-- /example -->

### Example 3

An axel with no registries.

<!-- example: scribble/reference/axel/nstates_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;

int main() {
  const auto data = Axel(std::vector<Registry>{});
  std::cout << data.nstates() << "\n";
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

<!-- example: scribble/reference/axel/nstates_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.nstates() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nstates: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nstates: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`depth`](depth.md): a related count
- [`nfields`](nfields.md): a related count
- [`shape`](shape.md): a related count
- [`minfields`](minfields.md): a related count

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="notnull.html">
    <span class="label">Previous</span>
    <span class="title">notnull</span>
  </a>
  <a class="next-link" href="nt.html">
    <span class="label">Next</span>
    <span class="title">nt</span>
  </a>
</div>

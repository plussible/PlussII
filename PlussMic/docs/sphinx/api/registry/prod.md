<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9397944af155 -->

# Registry::prod

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Registry::prod(pluss::kindle::Axis axis = pluss::kindle::Axis::State, bool skipnull = true) const
pluss::scribble::Slot pluss::scribble::Registry::prod(pluss::kindle::Axis axis, bool skipnull, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Multiplies the numbers of each track, or of each state across tracks.

## Parameters

| Parameter | Meaning |
|---|---|
| `axis` | `Axis::State` (default) reduces each track; `Axis::Field` reduces across the tracks at each state. |
| `skipnull` | True (default) leaves missing values out; false makes the result missing wherever a missing value took part. |

## Returns

A `Slot`: one value for each track with the default axis, one value for each state with `Axis::Field`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The product of each track.

<!-- example: scribble/reference/registry/prod_1.cpp -->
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
  std::cout << data.prod() << "\n";
  return 0;
}
```

Output

```text
0  24
1  240000
ptype: Series
```
<!-- /example -->

### Example 2

Across the tracks: one value for every state.

<!-- example: scribble/reference/registry/prod_2.cpp -->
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
  std::cout << data.prod(pluss::scribble::Axis::Field) << "\n";
  return 0;
}
```

Output

```text
0  30
1  20
2  120
3  80
ptype: Series
```
<!-- /example -->

### Example 3

A track that is not numbers is left out.

<!-- example: scribble/reference/registry/prod_3.cpp -->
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
  std::cout << data.prod() << "\n";
  return 0;
}
```

Output

```text
0  24
ptype: Series
```
<!-- /example -->

### Example 4

A missing value is left out by default.

<!-- example: scribble/reference/registry/prod_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.prod() << "\n";
  return 0;
}
```

Output

```text
0  24
1  240000
ptype: Series
```
<!-- /example -->

### Example 5

With `skipnull` false, a missing value makes the result missing.

<!-- example: scribble/reference/registry/prod_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.prod(pluss::scribble::Axis::State, false) << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  240000
ptype: Series
```
<!-- /example -->

### Example 6

Across tracks of different lengths, each state uses the tracks that have it.

<!-- example: scribble/reference/registry/prod_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0}))},
  });
  std::cout << data.prod(pluss::scribble::Axis::Field) << "\n";
  return 0;
}
```

Output

```text
0  30
1  20
2  4
3  2
ptype: Series
```
<!-- /example -->

### Example 7

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/prod_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.prod() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "prod: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
prod: Registry::prod: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`sum`](sum.md): a related reduction
- [`mean`](mean.md): a related reduction
- [`median`](median.md): a related reduction

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="pow.html">
    <span class="label">Previous</span>
    <span class="title">pow</span>
  </a>
  <a class="next-link" href="profiles.html">
    <span class="label">Next</span>
    <span class="title">profiles</span>
  </a>
</div>

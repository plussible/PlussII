<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3e2fa7bd925f -->

# Axel::count_kinds

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::Axel::count_kinds() const
```

## What It Does

Counts, for every track of every registry, the missing, NaN, positive infinite, negative infinite and finite values, and the total. The first four never overlap.

## Parameters

None.

## Returns

An `Axel` with one entry per kind for each track.

## Errors

Raises `pluss::Error` when the axel was declared without a value.

## Practical Examples

### Example 1

Counts of each kind of value, for every track.

<!-- example: scribble/reference/axel/count_kinds_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({-std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), 3.0, 5.0}), pluss::make_series({true, true, true, true, false}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))}}),
      Registry({{"score", Slot(pluss::make_series({1.0, 2.0, std::numeric_limits<double>::quiet_NaN(), 4.0, 5.0}), pluss::make_series({true, false, true, true, true}))}, {"visits", Slot(pluss::make_series({60.0, 70.0, 80.0, 90.0, 100.0}))}}),
  });
  std::cout << data.count_kinds().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=6
states=2
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
null   | Series | 2      | [1, 0]
nan    | Series | 2      | [1, 0]
posinf | Series | 2      | [1, 0]
neginf | Series | 2      | [1, 0]
finite | Series | 2      | [1, 5]
total  | Series | 2      | [5, 5]
========================================================================================================================
```
<!-- /example -->

### Example 2

A clean axel has only finite values.

<!-- example: scribble/reference/axel/count_kinds_2.cpp -->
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
  std::cout << data.count_kinds().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=6
states=2
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
null   | Series | 2      | [0, 0]
nan    | Series | 2      | [0, 0]
posinf | Series | 2      | [0, 0]
neginf | Series | 2      | [0, 0]
finite | Series | 2      | [3, 3]
total  | Series | 2      | [3, 3]
========================================================================================================================
```
<!-- /example -->

### Example 3

Tracks of different lengths are counted on their own length.

<!-- example: scribble/reference/axel/count_kinds_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0}))}}),
  });
  std::cout << data.count_kinds().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=6
states=2
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
null   | Series | 2      | [0, 0]
nan    | Series | 2      | [0, 0]
posinf | Series | 2      | [0, 0]
neginf | Series | 2      | [0, 0]
finite | Series | 2      | [3, 2]
total  | Series | 2      | [3, 2]
========================================================================================================================
```
<!-- /example -->

### Example 4

A track of text is counted too.

<!-- example: scribble/reference/axel/count_kinds_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"city", Slot(pluss::make_note({"Accra", "Tema"}))}, {"score", Slot(pluss::make_series({1.0, 2.0}))}}),
  });
  std::cout << data.count_kinds().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=6
states=2
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
null   | Series | 2      | [0, 0]
nan    | Series | 2      | [0, 0]
posinf | Series | 2      | [0, 0]
neginf | Series | 2      | [0, 0]
finite | Series | 2      | [2, 2]
total  | Series | 2      | [2, 2]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/count_kinds_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.count_kinds().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "count_kinds: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
count_kinds: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnull`](isnull.md): a neighbour
- [`isnan`](isnan.md): a neighbour
- [`isinf`](isinf.md): a neighbour
- [`invalid`](invalid.md): a neighbour
- [`dropnull`](dropnull.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="concat_depth.html">
    <span class="label">Previous</span>
    <span class="title">concat_depth</span>
  </a>
  <a class="next-link" href="defined.html">
    <span class="label">Next</span>
    <span class="title">defined</span>
  </a>
</div>

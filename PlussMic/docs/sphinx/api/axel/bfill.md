<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4bb48887fb73 -->

# Axel::bfill

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::Axel::bfill() const
```

## What It Does

Fills each missing value with the next present value after it, track by track and registry by registry. A missing value with nothing after it stays missing.

## Parameters

None.

## Returns

An `Axel` of the same depth and tracks.

## Errors

Raises `pluss::Error` when the axel was declared without a value.

## Practical Examples

### Example 1

A gap is filled from the right; a trailing gap has nothing to copy and stays.

<!-- example: scribble/reference/axel/bfill_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 9.0, 4.0, 9.0, 5.0}), pluss::make_series({false, true, true, false, true}))}}),
      Registry({{"score", Slot(pluss::make_series({1.0, 9.0, 9.0, 4.0}), pluss::make_series({true, false, false, true}))}}),
  });
  std::cout << data.bfill().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=5
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score | Series | 5      | [9, 9, 4, ..., 5]
========================================================================================================================
```
<!-- /example -->

### Example 2

Each registry fills on its own: a gap is never filled from another date.

<!-- example: scribble/reference/axel/bfill_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 9.0, 4.0, 9.0, 5.0}), pluss::make_series({false, true, true, false, true}))}}),
      Registry({{"score", Slot(pluss::make_series({1.0, 9.0, 9.0, 4.0}), pluss::make_series({true, false, false, true}))}}),
  });
  std::cout << data.bfill().registry(1) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score | Series | 4      | [1, 4, 4, 4]
========================================================================================================================
```
<!-- /example -->

### Example 3

Nothing missing, nothing changes.

<!-- example: scribble/reference/axel/bfill_3.cpp -->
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
  std::cout << data.bfill().registry(0) << "\n";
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
score  | Series | 3      | [3, 1, 4]
visits | Series | 3      | [10, 20, 30]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/bfill_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.bfill().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "bfill: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
bfill: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ffill`](ffill.md): fill from the left
- [`fillnull`](fillnull.md): fill with a value
- [`dropnull`](dropnull.md): remove the gaps

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="align_depth.html">
    <span class="label">Previous</span>
    <span class="title">align_depth</span>
  </a>
  <a class="next-link" href="cast.html">
    <span class="label">Next</span>
    <span class="title">cast</span>
  </a>
</div>

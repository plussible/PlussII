<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 37816f8e6c23 -->

# Axel::ndistinct

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::Axel::ndistinct(pluss::kindle::DistinctOptions options = {}) const
```

## What It Does

Counts the distinct values of each track, in every registry on its own. The result has one state per track.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | A `DistinctOptions`: `dropnull` (default true) leaves missing values out of the count; false counts them as one more value. |

## Returns

An `Axel` of the same depth holding the counts.

## Errors

Raises `pluss::Error` when the axel was declared without a value.

## Practical Examples

### Example 1

Count the distinct values per track and date.

<!-- example: scribble/reference/axel/ndistinct_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"city", Slot(pluss::make_note({"Accra", "Tema", "Accra", "Tema", "Ho"}))}, {"score", Slot(pluss::make_series({1.0, 2.0, 1.0, 1.0, 3.0}))}}),
      Registry({{"city", Slot(pluss::make_note({"Wa", "Wa", "Ho"}))}, {"score", Slot(pluss::make_series({5.0, 5.0, 6.0}))}}),
  });
  std::cout << data.ndistinct().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Series | 1      | [3]
score | Series | 1      | [3]
========================================================================================================================
```
<!-- /example -->

### Example 2

Missing values are not counted by default.

<!-- example: scribble/reference/axel/ndistinct_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({1.0, 2.0, 1.0, 9.0, 9.0}), pluss::make_series({true, true, true, false, false}))}}),
  });
  std::cout << data.ndistinct().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score | Series | 1      | [2]
========================================================================================================================
```
<!-- /example -->

### Example 3

With `dropnull` false the missing value counts as one more.

<!-- example: scribble/reference/axel/ndistinct_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({1.0, 2.0, 1.0, 9.0, 9.0}), pluss::make_series({true, true, true, false, false}))}}),
  });
  pluss::kindle::DistinctOptions options;
  options.dropnull = false;
  std::cout << data.ndistinct(options).registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score | Series | 1      | [3]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/ndistinct_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.ndistinct().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ndistinct: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ndistinct: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`distinct`](distinct.md): the values themselves
- [`freq`](freq.md): how often each occurs

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="minstates.html">
    <span class="label">Previous</span>
    <span class="title">minstates</span>
  </a>
  <a class="next-link" href="nfields.html">
    <span class="label">Next</span>
    <span class="title">nfields</span>
  </a>
</div>

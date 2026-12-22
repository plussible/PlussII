<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ce85d87f6e7c -->

# Axel::distinct

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::Axel::distinct(pluss::kindle::DistinctOptions options = {}) const
```

## What It Does

Keeps the distinct values of each track, in the order first seen, in every registry on its own. The tracks of a registry can end up with different lengths.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | A `DistinctOptions`: `dropnull` (default true) leaves missing values out; false keeps one missing value as a value of its own. |

## Returns

An `Axel` of the same depth whose tracks hold each value once.

## Errors

Raises `pluss::Error` when the axel was declared without a value.

## Practical Examples

### Example 1

Repeated values go; the first of each stays.

<!-- example: scribble/reference/axel/distinct_1.cpp -->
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
  std::cout << data.distinct().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note   | 3      | [Accra, Tema, Ho]
score | Series | 3      | [1, 2, 3]
========================================================================================================================
```
<!-- /example -->

### Example 2

Missing values are left out by default.

<!-- example: scribble/reference/axel/distinct_2.cpp -->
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
  std::cout << data.distinct().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score | Series | 2      | [1, 2]
========================================================================================================================
```
<!-- /example -->

### Example 3

With `dropnull` false one missing value stays as a value of its own.

<!-- example: scribble/reference/axel/distinct_3.cpp -->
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
  std::cout << data.distinct(options).registry(0) << "\n";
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
score | Series | 3      | [1, 2, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/distinct_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.distinct().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "distinct: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
distinct: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`freq`](freq.md): count each value
- [`ndistinct`](ndistinct.md): count the distinct values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="depth.html">
    <span class="label">Previous</span>
    <span class="title">depth</span>
  </a>
  <a class="next-link" href="dloc.html">
    <span class="label">Next</span>
    <span class="title">dloc</span>
  </a>
</div>

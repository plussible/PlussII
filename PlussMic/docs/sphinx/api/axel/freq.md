<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 20a4d0fb931a -->

# Axel::freq

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::Axel::freq(pluss::kindle::FreqOptions options = {}) const
```

## What It Does

Counts how often each value of each track occurs, most common first, in every registry on its own.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | A `FreqOptions`; its fields are listed below. |

### FreqOptions fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `top` | `std::int64_t` | `0` | Keep only this many of the most common values per track; 0 keeps all. |
| `dropnull` | `bool` | `true` | True leaves missing values out of the count; false counts them as a value. |

## Returns

An `Axel` of the same depth holding the values and their counts.

## Errors

Raises `pluss::Error` when the axel was declared without a value.

## Practical Examples

### Example 1

Count every value.

<!-- example: scribble/reference/axel/freq_1.cpp -->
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
  std::cout << data.freq().registry(0) << "\n";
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
city  | Series | 3      | [2, 2, 1]
score | Series | 3      | [3, 1, 1]
========================================================================================================================
```
<!-- /example -->

### Example 2

Keep only the most common value of each track with `top`.

<!-- example: scribble/reference/axel/freq_2.cpp -->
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
  pluss::kindle::FreqOptions options;
  options.top = 1;
  std::cout << data.freq(options).registry(0) << "\n";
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
city  | Series | 1      | [2]
score | Series | 1      | [3]
========================================================================================================================
```
<!-- /example -->

### Example 3

Missing values are left out of the count by default.

<!-- example: scribble/reference/axel/freq_3.cpp -->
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
  std::cout << data.freq().registry(0) << "\n";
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
score | Series | 2      | [2, 1]
========================================================================================================================
```
<!-- /example -->

### Example 4

With `dropnull` false they are counted as a value.

<!-- example: scribble/reference/axel/freq_4.cpp -->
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
  pluss::kindle::FreqOptions options;
  options.dropnull = false;
  std::cout << data.freq(options).registry(0) << "\n";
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
score | Series | 3      | [2, 2, 1]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/freq_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.freq().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "freq: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
freq: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`distinct`](distinct.md): the distinct values
- [`ndistinct`](ndistinct.md): how many there are

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="flow.html">
    <span class="label">Previous</span>
    <span class="title">flow</span>
  </a>
  <a class="next-link" href="has.html">
    <span class="label">Next</span>
    <span class="title">has</span>
  </a>
</div>

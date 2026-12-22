<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c43774499269 -->

# Axel::dropinvalid

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::Axel::dropinvalid(pluss::msharp::RangeView::Of<std::string_view> fields = {}, bool all = false) const
template <typename NameRange> pluss::scribble::Axel pluss::scribble::Axel::dropinvalid(const NameRange& fields, bool all = false) const
```

## What It Does

Removes, from every registry, the states where any track holds a missing value, a NaN or an infinity.

## Parameters

| Parameter | Meaning |
|---|---|
| `tracks` | The tracks to look at, a braced list, a vector or any range of names; empty (default) means every track. |
| `all` | False (default) removes a state when any track looked at holds the value; true removes it only when all of them do. |

## Returns

An `Axel` of the same depth; each registry is shortened on its own.

## Errors

Raises `pluss::Error` when a named track is not in a registry, and when the axel was declared without a value.

## Practical Examples

### Example 1

Remove the states that hold a missing value, a NaN or an infinity, in each date separately.

<!-- example: scribble/reference/axel/dropinvalid_1.cpp -->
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
  std::cout << data.dropinvalid().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 1      | [3]
visits | Series | 1      | [40]
========================================================================================================================
```
<!-- /example -->

### Example 2

A date with nothing to remove is returned as it was.

<!-- example: scribble/reference/axel/dropinvalid_2.cpp -->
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
  std::cout << data.dropinvalid().registry(0) << "\n";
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

### Example 3

The depth does not change, even when a date loses every state.

<!-- example: scribble/reference/axel/dropinvalid_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN()}))}}),
  });
  std::cout << data.dropinvalid().depth() << "\n";
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 4

A track that is text never causes a drop.

<!-- example: scribble/reference/axel/dropinvalid_4.cpp -->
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
  std::cout << data.dropinvalid().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note   | 2      | [Accra, Tema]
score | Series | 2      | [1, 2]
========================================================================================================================
```
<!-- /example -->

### Example 5

`tracks` names the tracks to look at: only `score` is tested.

<!-- example: scribble/reference/axel/dropinvalid_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, std::numeric_limits<double>::quiet_NaN()}))}}),
  });
  std::cout << data.dropinvalid({"score"}).registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 2      | [3, 4]
visits | Series | 2      | [10, NaN]
========================================================================================================================
```
<!-- /example -->

### Example 6

`all` true removes a state only when every track looked at holds the value.

<!-- example: scribble/reference/axel/dropinvalid_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, std::numeric_limits<double>::quiet_NaN()}))}}),
  });
  std::cout << data.dropinvalid({}, true).registry(0) << "\n";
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
score  | Series | 3      | [3, NaN, 4]
visits | Series | 3      | [10, 20, NaN]
========================================================================================================================
```
<!-- /example -->

### Example 7

An error: a track that is not there.

<!-- example: scribble/reference/axel/dropinvalid_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, std::numeric_limits<double>::quiet_NaN()}))}}),
  });
  try {
    std::cout << data.dropinvalid({"price"}).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropinvalid: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dropinvalid: Axel::dropinvalid: unknown track 'price'
```
<!-- /example -->

### Example 8

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/dropinvalid_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.dropinvalid().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropinvalid: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dropinvalid: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnull`](isnull.md): a neighbour
- [`isnan`](isnan.md): a neighbour
- [`isinf`](isinf.md): a neighbour
- [`invalid`](invalid.md): a neighbour
- [`dropnull`](dropnull.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dropinf.html">
    <span class="label">Previous</span>
    <span class="title">dropinf</span>
  </a>
  <a class="next-link" href="dropnan.html">
    <span class="label">Next</span>
    <span class="title">dropnan</span>
  </a>
</div>

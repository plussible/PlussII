<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5bdc16ba1612 -->

# Axel::notnull

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::Axel::notnull(const pluss::kindle::TabelizePolicy& policy) const
pluss::scribble::Axel pluss::scribble::Axel::notnull() const
```

## What It Does

Marks the values that are present: the opposite of [`isnull`](isnull.md). A NaN or an infinity is present, so it is true here.

## Parameters

| Parameter | Meaning |
|---|---|
| `policy` | A `TabelizePolicy`: how tracks of different lengths line up before the test (`align`, `align_by`, `fill`, `fill_scalar`, `fills`); without it the tracks are tested as they are. |

## Returns

An `Axel` of the same depth and tracks holding true and false for every state.

## Errors

Raises `pluss::Error` when the axel was declared without a value.

## Practical Examples

### Example 1

Mark the present values in two dates.

<!-- example: scribble/reference/axel/notnull_1.cpp -->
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
  std::cout << data.notnull().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=5
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 5      | [true, true, true, ..., false]
visits | Series | 5      | [true, true, true, ..., true]
========================================================================================================================
```
<!-- /example -->

### Example 2

Nothing to find: every flag is false (or true for the `not` forms).

<!-- example: scribble/reference/axel/notnull_2.cpp -->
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
  std::cout << data.notnull().registry(0) << "\n";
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
score  | Series | 3      | [true, true, true]
visits | Series | 3      | [true, true, true]
========================================================================================================================
```
<!-- /example -->

### Example 3

A track that is text is read too: it holds no NaN or infinity, so each flag says so.

<!-- example: scribble/reference/axel/notnull_3.cpp -->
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
  std::cout << data.notnull().registry(0) << "\n";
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
city  | Series | 2      | [true, true]
score | Series | 2      | [true, true]
========================================================================================================================
```
<!-- /example -->

### Example 4

Look at the flags of one track in the second date.

<!-- example: scribble/reference/axel/notnull_4.cpp -->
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
  std::cout << data.notnull().registry(1).tracks({"score"}) << "\n";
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
score | Series | 5      | [true, false, true, ..., true]
========================================================================================================================
```
<!-- /example -->

### Example 5

With a policy, tracks of different lengths line up first: the entry `visits` does not have is neither missing nor present, so it is false here (use `isabsent` to find it).

<!-- example: scribble/reference/axel/notnull_5.cpp -->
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
  pluss::kindle::TabelizePolicy policy;
  policy.align = pluss::kindle::Align::Outer;
  std::cout << data.notnull(policy).registry(0) << "\n";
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
score  | Series | 3      | [true, true, true]
visits | Series | 3      | [true, true, false]
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: the policy `Strict` refuses tracks of different lengths.

<!-- example: scribble/reference/axel/notnull_6.cpp -->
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
  pluss::kindle::TabelizePolicy strict;
  strict.align = pluss::kindle::Align::Strict;
  try {
    std::cout << data.notnull(strict).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "notnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
notnull: Axel::tabelize(strict): slot lengths differ; use inner/outer/left/right
```
<!-- /example -->

### Example 7

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/notnull_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.notnull().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "notnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
notnull: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnull`](isnull.md): a neighbour
- [`isnan`](isnan.md): a neighbour
- [`isinf`](isinf.md): a neighbour
- [`invalid`](invalid.md): a neighbour
- [`dropnull`](dropnull.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="notnan.html">
    <span class="label">Previous</span>
    <span class="title">notnan</span>
  </a>
  <a class="next-link" href="nstates.html">
    <span class="label">Next</span>
    <span class="title">nstates</span>
  </a>
</div>

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8116f8c81e21 -->

# Axel::fillabsent

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::Axel::fillabsent(const pluss::mic::FillValue& value) const
pluss::scribble::Axel pluss::scribble::Axel::fillabsent(const pluss::mic::FillValue& value, const pluss::kindle::TabelizePolicy& policy) const
```

## What It Does

Fills the entries a shorter track does not have, so every track of a registry reaches the same length. An absent entry is not a missing value: it is past the end of the track.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | What goes into an absent entry: a number, text or other `pluss::mic::FillValue`. |
| `policy` | A `TabelizePolicy`: how the tracks line up first; `align` must keep every entry (`Outer`, the default) and the other fields are read as in `tabelize`. |

## Returns

An `Axel` with equal-length tracks in every registry.

## Errors

Raises `pluss::Error` when the axel was declared without a value. Raises when the policy drops entries (`Inner`).

## Practical Examples

### Example 1

A shorter track is padded to the longest with a value.

<!-- example: scribble/reference/axel/fillabsent_1.cpp -->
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
  std::cout << data.fillabsent(pluss::mic::FillValue(0.0)).registry(0) << "\n";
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
visits | Series | 3      | [10, 20, 0]
========================================================================================================================
```
<!-- /example -->

### Example 2

Equal lengths: nothing to fill.

<!-- example: scribble/reference/axel/fillabsent_2.cpp -->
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
  std::cout << data.fillabsent(pluss::mic::FillValue(0.0)).registry(0) << "\n";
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

Text fills a text track.

<!-- example: scribble/reference/axel/fillabsent_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"city", Slot(pluss::make_note({"Accra", "Tema", "Ho"}))}, {"tag", Slot(pluss::make_note({"a"}))}}),
  });
  std::cout << data.fillabsent(pluss::mic::FillValue("n/a")).registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note  | 3      | [Accra, Tema, Ho]
tag   | Note  | 3      | [a, n/a, n/a]
========================================================================================================================
```
<!-- /example -->

### Example 4

Lined up by position with an explicit policy; the shorter track is padded at its end with the fill.

<!-- example: scribble/reference/axel/fillabsent_4.cpp -->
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
  policy.align_by = pluss::kindle::AlignBy::Pos;
  std::cout << data.fillabsent(pluss::mic::FillValue(9.0), policy).registry(0) << "\n";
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
visits | Series | 3      | [10, 20, 9]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: `Inner` drops entries instead of keeping them, so filling is refused.

<!-- example: scribble/reference/axel/fillabsent_5.cpp -->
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
  pluss::kindle::TabelizePolicy inner;
  inner.align = pluss::kindle::Align::Inner;
  try {
    std::cout << data.fillabsent(pluss::mic::FillValue(0.0), inner).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillabsent: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillabsent: Axel::fillabsent: outer alignment is required to retain all states
```
<!-- /example -->

### Example 6

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/fillabsent_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.fillabsent(pluss::mic::FillValue(0.0)).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillabsent: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillabsent: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isabsent`](isabsent.md): mark the absent entries
- [`fillnull`](fillnull.md): fill the missing values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fieldaxis.html">
    <span class="label">Previous</span>
    <span class="title">fieldaxis</span>
  </a>
  <a class="next-link" href="fillinf.html">
    <span class="label">Next</span>
    <span class="title">fillinf</span>
  </a>
</div>

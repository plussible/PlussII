<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ee8351438f4a -->

# AxelFieldAxisAccessor::match

[Back to AxelFieldAxisAccessor API Reference](../../axel_fieldaxis_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::AxelFieldAxisAccessor::match(std::string_view pattern) const
```

## What It Does

Keeps the tracks whose whole name matches a regular expression, in every registry.

## Parameters

| Parameter | Meaning |
|---|---|
| `pattern` | A regular expression the whole track name must match. |

## Returns

An `Axel` with the matching tracks.

## Errors

Raises `pluss::Error` when the pattern is not valid, and when the axel was declared without a value.

## Practical Examples

### Example 1

A pattern for the score tracks.

<!-- example: scribble/reference/axel_fieldaxis/match_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score_a", Slot(pluss::make_series({1.0, 2.0}))}, {"score_b", Slot(pluss::make_series({3.0, 4.0}))}, {"Visits", Slot(pluss::make_series({5.0, 6.0}))}, {"city", Slot(pluss::make_note({"Accra", "Tema"}))}}),
  });
  std::cout << data.fieldaxis().match("score_.").registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track   | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score_a | Series | 2      | [1, 2]
score_b | Series | 2      | [3, 4]
========================================================================================================================
```
<!-- /example -->

### Example 2

The whole name must match: a part is not enough.

<!-- example: scribble/reference/axel_fieldaxis/match_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score_a", Slot(pluss::make_series({1.0, 2.0}))}, {"score_b", Slot(pluss::make_series({3.0, 4.0}))}, {"Visits", Slot(pluss::make_series({5.0, 6.0}))}, {"city", Slot(pluss::make_note({"Accra", "Tema"}))}}),
  });
  std::cout << data.fieldaxis().match("score").registry(0).nfields() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 3

Alternatives.

<!-- example: scribble/reference/axel_fieldaxis/match_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score_a", Slot(pluss::make_series({1.0, 2.0}))}, {"score_b", Slot(pluss::make_series({3.0, 4.0}))}, {"Visits", Slot(pluss::make_series({5.0, 6.0}))}, {"city", Slot(pluss::make_note({"Accra", "Tema"}))}}),
  });
  std::cout << data.fieldaxis().match("city|Visits").registry(0) << "\n";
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
Visits | Series | 2      | [5, 6]
city   | Note   | 2      | [Accra, Tema]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a pattern that is not valid.

<!-- example: scribble/reference/axel_fieldaxis/match_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score_a", Slot(pluss::make_series({1.0, 2.0}))}, {"score_b", Slot(pluss::make_series({3.0, 4.0}))}, {"Visits", Slot(pluss::make_series({5.0, 6.0}))}, {"city", Slot(pluss::make_note({"Accra", "Tema"}))}}),
  });
  try {
    std::cout << data.fieldaxis().match("(").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "match: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
match: Axel::fieldaxis().match: invalid regex '(': The expression contained mismatched ( and ).
```
<!-- /example -->

### Example 5

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel_fieldaxis/match_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.fieldaxis().match("a").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "match: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
match: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`like`](like.md): a neighbour
- [`prefix`](prefix.md): a neighbour
- [`suffix`](suffix.md): a neighbour
- [`series`](series.md): a neighbour
- [`note`](note.md): a neighbour
- [`timeline`](timeline.md): a neighbour
- [`duration`](duration.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="like.html">
    <span class="label">Previous</span>
    <span class="title">like</span>
  </a>
  <a class="next-link" href="mixed.html">
    <span class="label">Next</span>
    <span class="title">mixed</span>
  </a>
</div>

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1e134a0edddd -->

# Registry::tally

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::tally(std::int64_t top_n = 0, bool dropnull = true) const
pluss::scribble::Registry pluss::scribble::Registry::tally(pluss::msharp::RangeView::Of<std::string_view> fields, std::int64_t top_n = 0, bool dropnull = true) const
```

## What It Does

Counts how often each distinct value appears in each track, most frequent first.

## Parameters

| Parameter | Meaning |
|---|---|
| `fields` | The tracks to count; without them every track. |
| `top_n` | How many of the most frequent values to keep; 0 (default) keeps all. |
| `dropnull` | True (default) leaves missing values out; false counts them as a value. |

## Returns

A new `Registry` of values and counts for each track.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

How often each value appears in each track, most frequent first.

<!-- example: scribble/reference/registry/tally_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Accra", "Ho"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.tally() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note   | 3      | [Accra, Ho, Tema]
score | Series | 3      | [3, 2, 1]
count | Series | 3      | [2, 1, 1]
========================================================================================================================
```
<!-- /example -->

### Example 2

Only the most frequent values: `top_n` keeps that many.

<!-- example: scribble/reference/registry/tally_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Accra", "Ho"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.tally(1) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note   | 1      | [Accra]
score | Series | 1      | [3]
count | Series | 1      | [2]
========================================================================================================================
```
<!-- /example -->

### Example 3

Choose the tracks to count.

<!-- example: scribble/reference/registry/tally_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Accra", "Ho"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.tally(std::vector<std::string_view>{"city"}) << "\n";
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
city  | Note   | 3      | [Accra, Ho, Tema]
count | Series | 3      | [2, 1, 1]
========================================================================================================================
```
<!-- /example -->

### Example 4

A missing value is left out by default.

<!-- example: scribble/reference/registry/tally_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 9.0, 1.0, 2.0}), pluss::make_series({true, false, true, true}))},
  });
  std::cout << data.tally() << "\n";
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
x     | Series | 2      | [1, 2]
count | Series | 2      | [2, 1]
========================================================================================================================
```
<!-- /example -->

### Example 5

With `dropnull` false, missing values are counted as a value.

<!-- example: scribble/reference/registry/tally_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 9.0, 1.0, 2.0}), pluss::make_series({true, false, true, true}))},
  });
  std::cout << data.tally(0, false) << "\n";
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
x     | Series | 3      | [1, NULL, 2]
count | Series | 3      | [2, 1, 1]
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: a named track must exist.

<!-- example: scribble/reference/registry/tally_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Accra", "Ho"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 3.0, 2.0}))},
  });
  try {
    std::cout << data.tally(std::vector<std::string_view>{"height"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tally: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tally: Registry::tally: unknown track 'height'
```
<!-- /example -->

### Example 7

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/tally_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.tally() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tally: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tally: Registry::tally: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`mode`](mode.md): only the most frequent
- [`ndistinct`](ndistinct.md): how many different values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="take.html">
    <span class="label">Previous</span>
    <span class="title">take</span>
  </a>
  <a class="next-link" href="tfidf.html">
    <span class="label">Next</span>
    <span class="title">tfidf</span>
  </a>
</div>

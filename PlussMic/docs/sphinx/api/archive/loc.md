<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ea90dbb3db25 -->

# Archive::loc

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Archive::loc(std::string_view label) const
pluss::kindle::Catalog pluss::kindle::Archive::loc(std::int64_t label) const
pluss::kindle::Catalog pluss::kindle::Archive::loc(const pluss::Timeline& label) const
```

## What It Does

Returns the catalog that carries a depth label. The label can be text, a whole number or a timeline value, one overload for each; the archive's depth labels (see [`label`](label.md)) must be of the kind that is searched.

## Parameters

| Parameter | Meaning |
|---|---|
| `label` | The depth label to find. Text (`std::string_view`), a whole number (`std::int64_t`) or a scalar `pluss::Timeline`. |

## Returns

A `Catalog`: the first catalog whose label matches.

## Errors

Raises `pluss::Error` when the archive has no depth labels, when the label is not found, when a whole number is searched in labels that are not numbers, when a timeline label is not a single value, and when the archive was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- Text label
- Whole number label
- Timeline label
- Label not found
- No depth labels
- Undefined archive

### Example 1

Look a catalog up by text.

<!-- example: kindle/reference/archive/loc_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Stream(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Stream(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << data.loc("tue") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 3       | [2, 7, 1]                                        
visits                   | Series       | Series[float64]  | 3       | [40, 50, 60]                                     
========================================================================================================================
```
<!-- /example -->

### Example 2

Look a catalog up by a whole number label.

<!-- example: kindle/reference/archive/loc_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0}))}}),
  },
      Stream(pluss::make_series(std::vector<std::int64_t>{2024, 2025})));
  std::cout << data.loc(std::int64_t{2025}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 2       | [2, 7]                                           
========================================================================================================================
```
<!-- /example -->

### Example 3

Look a catalog up by a point in time.

<!-- example: kindle/reference/archive/loc_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0}))}}),
  },
      Stream(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-02-01T00:00:00Z"})));
  std::cout << data.loc(pluss::make_timeline({"2024-02-01T00:00:00Z"})) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 2       | [2, 7]                                           
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: that label is not in the archive.

<!-- example: kindle/reference/archive/loc_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Stream(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Stream(pluss::make_note({"mon", "tue", "wed"})));
  try {
    std::cout << data.loc("sun") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "loc: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
loc: Archive::loc(string): label not found
```
<!-- /example -->

### Example 5

An error: the archive has no depth labels.

<!-- example: kindle/reference/archive/loc_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  try {
    std::cout << data.loc("tue") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "loc: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
loc: Archive::loc(string): depth labels are not set
```
<!-- /example -->

### Example 6

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/loc_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.loc("tue") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "loc: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
loc: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`dloc`](dloc.md): read by position
- [`catalog`](catalog.md): read by position
- [`label`](label.md): set and read the depth labels

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="label.html">
    <span class="label">Previous</span>
    <span class="title">label</span>
  </a>
  <a class="next-link" href="map.html">
    <span class="label">Next</span>
    <span class="title">map</span>
  </a>
</div>

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 83ebf05aa30c -->

# Catalog::extend

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::extend(const pluss::kindle::Catalog& other, pluss::table::FrameMatchRule keys = pluss::table::FrameMatchRule::Unite, bool fresh_labels = false, bool reject_repeated_labels = false) const
```

## What It Does

Adds the rows of another catalog after the rows of this one.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The catalog whose rows are added. |
| `keys` | Which keys the result has: `Unite` (default) every key, `Common` those both have, `KeepLeft`, `KeepRight`. |
| `fresh_labels` | True gives the result new labels in order; false (default) keeps the labels of both. |
| `reject_repeated_labels` | True raises an error when a label appears on both sides; default false. |

## Returns

A new `Catalog`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Put the rows of one catalog after the rows of another.

<!-- example: kindle/reference/catalog/extend_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto more = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  std::cout << people.extend(more) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [id, city]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 8       | [1, 2, 3, ..., 4]                                
city                     | Note         | Note             | 8       | [Accra, Tema, Ho, ..., Wa]                       
========================================================================================================================
```
<!-- /example -->

### Example 2

Keys one side lacks are absent in that side's rows, not missing.

<!-- example: kindle/reference/catalog/extend_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Catalog({
      {"id", Stream(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Stream(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  std::cout << people.extend(scores) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [id, city, score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 7       | [1, 2, 3, ..., 5]                                
city                     | Note         | Note             | 4       | [Accra, Tema, Ho, Wa]                            
score                    | Series       | Series[float64]  | 3       | [20, 30, 50]                                     
========================================================================================================================
```
<!-- /example -->

### Example 3

`Common` keeps only the keys both have.

<!-- example: kindle/reference/catalog/extend_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Catalog({
      {"id", Stream(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Stream(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  std::cout << people.extend(scores, pluss::table::FrameMatchRule::Common) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [id]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 7       | [1, 2, 3, ..., 5]                                
========================================================================================================================
```
<!-- /example -->

### Example 4

`KeepLeft` keeps the left keys.

<!-- example: kindle/reference/catalog/extend_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Catalog({
      {"id", Stream(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Stream(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  std::cout << people.extend(scores, pluss::table::FrameMatchRule::KeepLeft) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [id, city]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 7       | [1, 2, 3, ..., 5]                                
city                     | Note         | Note             | 4       | [Accra, Tema, Ho, Wa]                            
========================================================================================================================
```
<!-- /example -->

### Example 5

`KeepRight` keeps the right keys.

<!-- example: kindle/reference/catalog/extend_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Catalog({
      {"id", Stream(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Stream(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  std::cout << people.extend(scores, pluss::table::FrameMatchRule::KeepRight) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [id, score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 7       | [1, 2, 3, ..., 5]                                
score                    | Series       | Series[float64]  | 3       | [20, 30, 50]                                     
========================================================================================================================
```
<!-- /example -->

### Example 6

`fresh_labels` renumbers the labels of the result.

<!-- example: kindle/reference/catalog/extend_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto more = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  std::cout << people.extend(more, pluss::table::FrameMatchRule::Unite, true) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [id, city]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 8       | [1, 2, 3, ..., 4]                                
city                     | Note         | Note             | 8       | [Accra, Tema, Ho, ..., Wa]                       
========================================================================================================================
```
<!-- /example -->

### Example 7

Labelled catalogs: a label on both sides is kept by default.

<!-- example: kindle/reference/catalog/extend_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto left = Catalog({{"v", Stream(pluss::make_series({1.0, 2.0})).with_label(pluss::table::Shelf(pluss::make_note({"a", "b"})))}});
  const auto right = Catalog({{"v", Stream(pluss::make_series({3.0, 4.0})).with_label(pluss::table::Shelf(pluss::make_note({"b", "c"})))}});
  std::cout << left.extend(right) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [v]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 4       | [1, 2, 3, 4]                                     
========================================================================================================================
```
<!-- /example -->

### Example 8

An error: with `reject_repeated_labels`, a label on both sides is refused.

<!-- example: kindle/reference/catalog/extend_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto left = Catalog({{"v", Stream(pluss::make_series({1.0, 2.0})).with_label(pluss::table::Shelf(pluss::make_note({"a", "b"})))}});
  const auto right = Catalog({{"v", Stream(pluss::make_series({3.0, 4.0})).with_label(pluss::table::Shelf(pluss::make_note({"b", "c"})))}});
  try {
    std::cout << left.extend(right, pluss::table::FrameMatchRule::Unite, false, true) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "extend: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
extend: Catalog::extend: a label appears in both catalogs, and reject_repeated_labels is true
```
<!-- /example -->

### Example 9

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/extend_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Catalog({
      {"id", Stream(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Stream(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  Catalog none;
  try {
    std::cout << none.extend(none) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "extend: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
extend: Catalog::extend: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`join`](join.md): match rows on keys
- [`combine`](combine.md): combine by key

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="exp.html">
    <span class="label">Previous</span>
    <span class="title">exp</span>
  </a>
  <a class="next-link" href="factor.html">
    <span class="label">Next</span>
    <span class="title">factor</span>
  </a>
</div>

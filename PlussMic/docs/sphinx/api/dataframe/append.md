<!-- pluss-hand-authored -->

# DataFrame::append

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::append(const DataFrame& other) const
```

## What It Does

Puts the cases of `other` beneath the cases of this frame and returns the longer frame. It is the strict form of [`extend`](extend.md): the two frames must have exactly the same features, matched by name, and each feature must have the same kind and, for numbers, the same dtype in both. Nothing is padded, converted or promoted to make two frames fit. The result lists its features in the order of this frame.

### Case labels

When both frames label their cases, the result keeps the labels, this frame's first and then the other's, and a repeated label is allowed. When either frame has no labels of its own, that is, only the default numbering from 0, the result is numbered from 0 across all its cases. The title of this frame is kept.

### How it differs from `extend`

| | `append` | [`extend`](extend.md) |
|---|---|---|
| Features | Must be the same names in both frames, in any order. A difference is an error. | Reconciled by a rule: `Unite` (the default) keeps every feature and fills the missing cells with `NULL`; `Common`, `KeepLeft` and `KeepRight` drop the rest. |
| Kinds and dtypes | Must agree; nothing is converted. | Kinds must agree for the features that are stacked. |
| Case labels | Kept when both frames are labelled, otherwise numbered afresh. | Both axes are joined as they are; `fresh_cases` numbers afresh, and `reject_repeated_cases` refuses a repeated label. |
| Use it for | Putting back together pieces of one table that must have the same shape, and failing loudly when they do not. | Stacking frames whose features may differ. |

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The frame whose cases are placed after this frame's. It must have the same feature names as this frame; their order may differ. |

## Returns

A new `DataFrame` with the cases of this frame followed by the cases of `other`, titled as this frame is. Neither input changes.

## Errors

Raises `pluss::Error`, with a message that begins `DataFrame::append`, when the frames have a different number of features, when a feature of this frame is not in `other`, and when a feature has a different kind or dtype in the two frames.

## Practical Examples

### Example 1

Two months of orders with the same features are joined into one table.

<!-- example: table/reference/dataframe/append_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  pluss::tils::OutputEngine out;
  // January and February orders, with the same two features.
  const DataFrame january({{"order", Shelf(pluss::make_series({1.0, 2.0}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema"}))}});
  const DataFrame february({{"order", Shelf(pluss::make_series({3.0, 4.0, 5.0}))}, {"city", Shelf(pluss::make_note({"Kumasi", "Accra", "Tema"}))}});
  out.writeln(january.append(february).to_string());
  return 0;
}
```

Output

```text
====================
     | order  city  
--------------------
0    | 1      Accra 
1    | 2      Tema  
2    | 3      Kumasi
3    | 4      Accra 
4    | 5      Tema  
--------------------
[5 cs x 2 feat]
```
<!-- /example -->

### Example 2

The second frame lists its features in the other order. They are matched by name, and the result keeps the order of the first.

<!-- example: table/reference/dataframe/append_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  pluss::tils::OutputEngine out;
  // The second frame lists its features in the other order: they are matched by name, and the result keeps the order of the first.
  const DataFrame first({{"order", Shelf(pluss::make_series({1.0, 2.0}))}, {"total", Shelf(pluss::make_series({10.5, 20.0}))}});
  const DataFrame second({{"total", Shelf(pluss::make_series({7.25}))}, {"order", Shelf(pluss::make_series({3.0}))}});
  out.writeln(first.append(second).to_string());
  return 0;
}
```

Output

```text
===================
     | order  total
-------------------
0    | 1      10.5 
1    | 2      20   
2    | 3      7.25 
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

Frames with a different number of features are refused.

<!-- example: table/reference/dataframe/append_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  pluss::tils::OutputEngine out;
  // The frames hold the same feature names but a different number of them.
  try {
    const DataFrame wide({{"order", Shelf(pluss::make_series({1.0}))}, {"total", Shelf(pluss::make_series({10.0}))}});
    const DataFrame narrow({{"order", Shelf(pluss::make_series({2.0}))}});
    wide.append(narrow);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
DataFrame::append: both frames must have the same features
```
<!-- /example -->

### Example 4

A feature that the other frame does not have is refused, even when the counts agree.

<!-- example: table/reference/dataframe/append_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  pluss::tils::OutputEngine out;
  // The same number of features, but one name is not in the other frame.
  try {
    const DataFrame first({{"order", Shelf(pluss::make_series({1.0}))}, {"total", Shelf(pluss::make_series({10.0}))}});
    const DataFrame second({{"order", Shelf(pluss::make_series({2.0}))}, {"amount", Shelf(pluss::make_series({5.0}))}});
    first.append(second);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
DataFrame::append: the other frame has no feature total
```
<!-- /example -->

### Example 5

A feature that is numbers in one frame and text in the other is refused, not converted.

<!-- example: table/reference/dataframe/append_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  pluss::tils::OutputEngine out;
  // A feature that is numbers in one frame and text in the other is not converted.
  try {
    const DataFrame numbers({{"code", Shelf(pluss::make_series({1.0, 2.0}))}});
    const DataFrame labels({{"code", Shelf(pluss::make_note({"a", "b"}))}});
    numbers.append(labels);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
DataFrame::append: value features must use the same Shelf kind
```
<!-- /example -->

### Example 6

A feature that holds whole numbers in one frame and decimal numbers in the other is refused, not promoted.

<!-- example: table/reference/dataframe/append_6.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  pluss::tils::OutputEngine out;
  // Whole numbers in one frame and decimal numbers in the other are different dtypes, and are not promoted.
  try {
    const DataFrame counts({{"units", Shelf(pluss::make_series({1, 2}))}});
    const DataFrame amounts({{"units", Shelf(pluss::make_series({1.5, 2.5}))}});
    counts.append(amounts);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
DataFrame::append: numeric value features must use the same dtype
```
<!-- /example -->

### Example 7

Labelled frames. `append` and `extend` both keep the labels of the two frames, this frame's first.

<!-- example: table/reference/dataframe/append_7.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  pluss::tils::OutputEngine out;
  // Each frame labels its cases. The labelled frames are stacked with append and with extend.
  const DataFrame january({{"amount", Shelf(pluss::make_series({100.0, 150.0}))}}, Shelf(pluss::make_note({"a", "b"})));
  const DataFrame february({{"amount", Shelf(pluss::make_series({200.0, 50.0}))}}, Shelf(pluss::make_note({"c", "d"})));
  out.writeln("append");
  out.writeln(january.append(february).to_string());
  out.writeln("extend");
  out.writeln(january.extend(february).to_string());
  return 0;
}
```

Output

```text
append
=============
     | amount
-------------
a    | 100   
b    | 150   
c    | 200   
d    | 50    
-------------
[4 cs x 1 feat]
extend
=============
     | amount
-------------
a    | 100   
b    | 150   
c    | 200   
d    | 50    
-------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 8

Frames without labels of their own are numbered from 0 across both.

<!-- example: table/reference/dataframe/append_8.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils.h>

using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  pluss::tils::OutputEngine out;
  // Frames with no labels of their own: the result is numbered from 0 across both.
  const DataFrame first({{"amount", Shelf(pluss::make_series({100.0, 150.0}))}});
  const DataFrame second({{"amount", Shelf(pluss::make_series({200.0}))}});
  out.writeln(first.append(second).to_string());
  return 0;
}
```

Output

```text
=============
     | amount
-------------
0    | 100   
1    | 150   
2    | 200   
-------------
[3 cs x 1 feat]
```
<!-- /example -->

## See Also

- [`DataFrame::extend`](extend.md): stack frames whose features differ, with a rule for the difference.
- [`DataFrame::combine`](combine.md): bring in more features about the same cases.
- [`Shelf::append`](../shelf/append.md): the same strict rule for one column.

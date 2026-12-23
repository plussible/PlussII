<!-- pluss-hand-authored -->

# DataFrameCastAccessor::note

[Back to DataFrameCastAccessor API Reference](../../dataframe_cast_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameCastAccessor::note() const
```

## What It Does

Casts every feature currently bound on the accessor to `Note`, preserving the same
feature names and case labels.

- This is the cleanest way to stringify a selected subframe without writing one
  `CastSpec` per feature.

## Parameters

`None`

## Returns

`DataFrame`
    A new frame with the bound features rendered as text-backed `Note` columns.

## Errors

Raises `pluss::Error` when the frame was declared without a value.

## Practical Examples

### Example 1

Cast every feature of a frame to text.

<!-- example: table/reference/dataframe_cast/note_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"count", Shelf(pluss::make_series({3, 14, 159}))},
      {"price", Shelf(pluss::make_series({1.5, 2.25, 3.0}))},
  });
  std::cout << df.cast().note() << "\n";
  return 0;
}
```

Output

```text
===================
     | count  price
-------------------
0    | 3      1.5  
1    | 14     2.25 
2    | 159    3    
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 2

Text that is already text stays as it is.

<!-- example: table/reference/dataframe_cast/note_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"whole", Shelf(pluss::make_note({"3", "14", "159"}))},
      {"part",  Shelf(pluss::make_note({"1.5", "2.25", "x"}))},
  });
  std::cout << df.cast().note() << "\n";
  return 0;
}
```

Output

```text
==================
     | whole  part
------------------
0    | 3      1.5 
1    | 14     2.25
2    | 159    x   
------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

A frame of times becomes text too.

<!-- example: table/reference/dataframe_cast/note_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({{"when", Shelf(pluss::make_timeline({"2024-03-14T09:30:00Z", "2024-12-25T00:00:00Z"}))}});
  std::cout << df.cast().note() << "\n";
  return 0;
}
```

Output

```text
=============================
     | when                  
-----------------------------
0    | 2024-03-14T09:30:00.0~
1    | 2024-12-25T00:00:00.0~
-----------------------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 4

A frame declared without a value raises.

<!-- example: table/reference/dataframe_cast/note_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  DataFrame df;
  try {
    std::cout << df.cast().note() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "note: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
note: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::cast`](../dataframe/cast.md): enters the accessor and supplies shared
  `ShelfCastOptions`.
- [`DataFrameCastAccessor::series`](series.md),
  [`DataFrameCastAccessor::timeline`](timeline.md): the other payload-family targets.



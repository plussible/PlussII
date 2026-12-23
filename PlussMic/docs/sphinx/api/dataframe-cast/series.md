<!-- pluss-hand-authored -->

# DataFrameCastAccessor::series

[Back to DataFrameCastAccessor API Reference](../../dataframe_cast_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameCastAccessor::series() const
```

## What It Does

Casts every feature currently bound on the accessor to `Series`, using the shared
`ShelfCastOptions` that were supplied at `DataFrame::cast(...)` entry time.

- `options.series_dtype` controls the concrete numeric dtype when the source is
  `Note`, `Timeline`, or `Duration`.
- Unparseable `Note -> Series` cells become `NULL`.

## Parameters

`None`

## Returns

`DataFrame`
    A new frame with the same feature names, same case labels, and every bound
    feature converted to `Series`.

## Errors

Raises `pluss::Error` when the frame was declared without a value. Text that is not a number is not an error: it becomes a missing value.

## Practical Examples

### Example 1

Text that holds numbers becomes a numeric series.

<!-- example: table/reference/dataframe_cast/series_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({{"whole", Shelf(pluss::make_note({"3", "14", "159"}))}});
  std::cout << df.cast().series() << "\n";
  return 0;
}
```

Output

```text
============
     | whole
------------
0    | 3    
1    | 14   
2    | 159  
------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

Text that is not a number becomes a missing value.

<!-- example: table/reference/dataframe_cast/series_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"whole", Shelf(pluss::make_note({"3", "14", "159"}))},
      {"part",  Shelf(pluss::make_note({"1.5", "2.25", "x"}))},
  });
  std::cout << df.cast().series() << "\n";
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
2    | 159    NULL
------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

`series_dtype` chooses the number type of the result.

<!-- example: table/reference/dataframe_cast/series_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({{"whole", Shelf(pluss::make_note({"3", "14", "159"}))}});
  ShelfCastOptions options;
  options.series_dtype = pluss::codem::ScalarType::Int64;
  std::cout << df.cast(options).series() << "\n";
  return 0;
}
```

Output

```text
============
     | whole
------------
0    | 3    
1    | 14   
2    | 159  
------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 4

A frame declared without a value raises.

<!-- example: table/reference/dataframe_cast/series_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  DataFrame df;
  try {
    std::cout << df.cast().series() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "series: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
series: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::cast`](../dataframe/cast.md): enters the accessor and supplies shared
  `ShelfCastOptions`.
- [`DataFrameCastAccessor::timeline`](timeline.md),
  [`DataFrameCastAccessor::note`](note.md): the other payload-family targets.



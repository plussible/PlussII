<!-- pluss-hand-authored -->

# DataFrameCastAccessor::duration

[Back to DataFrameCastAccessor API Reference](../../dataframe_cast_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameCastAccessor::duration() const
```

## What It Does

Casts every feature currently bound on the accessor to `Duration` (signed nanoseconds), using the shared
`ShelfCastOptions` from `DataFrame::cast(...)`. Each feature follows the rules of
[`ShelfCastAccessor::duration`](../shelf-cast/duration.md): an `Int64` series is read as nanoseconds, and a
`Note` must hold exact signed nanoseconds as decimal text or ISO 8601 duration text such as `PT1S`.

- `options.format` is not accepted for `Duration` and throws.

## Parameters

`None`

## Returns

`DataFrame`
    A new frame with the same feature names and case labels, with every bound feature converted to
    `Duration`.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Cast an `Int64` column and a text column together.

<!-- example: table/reference/dataframe_cast/duration_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"ns",  Shelf(pluss::make_series(std::vector<std::int64_t>{1500000000, 60000000000}, {2}))},
      {"txt", Shelf(pluss::make_note({"2000000000", "-5"}))},
  });

  std::cout << df.cast().duration();
  return 0;
}
```

Output

```text
==============================
     | ns      txt            
------------------------------
0    | PT1.5S  PT2S           
1    | PT1M    -PT0.000000005S
------------------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 2

A text value that is not an exact nanosecond count becomes `NULL` when `invalid` is `Null`.

<!-- example: table/reference/dataframe_cast/duration_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  ShelfCastOptions options;
  options.invalid = ParseInvalid::Null;

  auto messy = DataFrame({{"txt", Shelf(pluss::make_note({"2000000000", "soon"}))}});

  std::cout << messy.cast(options).duration();
  return 0;
}
```

Output

```text
===========
     | txt 
-----------
0    | PT2S
1    | NULL
-----------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 3

A floating-point column is refused.

<!-- example: table/reference/dataframe_cast/duration_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto floats = DataFrame({{"x", Shelf(pluss::make_series({1.5, 2.5}))}});

  try {
    auto out = floats.cast().duration();
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::cast(Duration): Series source must have Int64 dtype
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_cast/duration_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"ns",  Shelf(pluss::make_series(std::vector<std::int64_t>{1500000000, 60000000000}, {2}))},
      {"txt", Shelf(pluss::make_note({"2000000000", "-5"}))},
  });
  DataFrame bad;
  try {
    std::cout << bad.cast().duration();
  } catch (const pluss::Error& e) {
    std::cout << "duration: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
duration: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::cast`](../dataframe/cast.md): enters the accessor and supplies shared `ShelfCastOptions`.
- [`DataFrameCastAccessor::timeline`](timeline.md): the point-in-time target.



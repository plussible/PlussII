<!-- pluss-hand-authored -->

# DataFrameCastAccessor::timeline

[Back to DataFrameCastAccessor API Reference](../../dataframe_cast_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameCastAccessor::timeline() const
```

## What It Does

Casts every feature currently bound on the accessor to `Timeline`, using the shared
`format` and `invalid` policy from `ShelfCastOptions` if the sources are text.

- `options.format` is consulted when parsing `Note` text as datetimes.
- `options.invalid = ParseInvalid::Null` turns unparseable text cells into `NULL`
  instead of raising.

## Parameters

`None`

## Returns

`DataFrame`
    A new frame with the bound features converted to `Timeline`.

## Errors

Raises `pluss::Error` when the frame was declared without a value, and when text is not a date and `options.invalid` is `Raise` (default).

## Practical Examples

### Example 1

Text that holds dates becomes times.

<!-- example: table/reference/dataframe_cast/timeline_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"day", Shelf(pluss::make_note({"2024-03-14", "2024-12-25"}))},
  });
  std::cout << df.cast().timeline() << "\n";
  return 0;
}
```

Output

```text
=================
     | day       
-----------------
0    | 2024-03-14
1    | 2024-12-25
-----------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 2

`format` says how the text is laid out.

<!-- example: table/reference/dataframe_cast/timeline_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({{"day", Shelf(pluss::make_note({"14/03/2024", "25/12/2024"}))}});
  ShelfCastOptions options;
  options.format = "%d/%m/%Y";
  std::cout << df.cast(options).timeline() << "\n";
  return 0;
}
```

Output

```text
=================
     | day       
-----------------
0    | 2024-03-14
1    | 2024-12-25
-----------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 3

`invalid` set to `Null` turns text that is not a date into a missing value.

<!-- example: table/reference/dataframe_cast/timeline_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({{"day", Shelf(pluss::make_note({"2024-03-14", "not a date"}))}});
  ShelfCastOptions options;
  options.invalid = ParseInvalid::Null;
  std::cout << df.cast(options).timeline() << "\n";
  return 0;
}
```

Output

```text
=================
     | day       
-----------------
0    | 2024-03-14
1    | NULL      
-----------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 4

Text that is not a date raises by default.

<!-- example: table/reference/dataframe_cast/timeline_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({{"day", Shelf(pluss::make_note({"2024-03-14", "not a date"}))}});
  try {
    std::cout << df.cast().timeline() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "timeline: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
timeline: moment: failed to parse datetime
```
<!-- /example -->

## See Also

- [`DataFrame::cast`](../dataframe/cast.md): enters the accessor and supplies shared
  `ShelfCastOptions`.



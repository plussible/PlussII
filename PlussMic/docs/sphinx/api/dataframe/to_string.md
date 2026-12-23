<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 14cfaba3a439 -->

# DataFrame::to_string

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
std::string DataFrame::to_string(const display::DisplayOptions& options = {}) const
```

## What It Does

Returns the frame's rendered box-table text as a `std::string` — the exact same
text `operator<<` writes when you do `std::cout << frame`, and the same text
[`show()`](show.md)'s explicit-stream overload writes plus a trailing newline. Reach
for `to_string()` specifically when you want the rendered text itself (to log it,
compare it in a test, embed it in another string, and so on) rather than printing it
as a side effect.

- `to_string()` never has a trailing newline; `std::cout << frame` also doesn't add
  one, but [`show()`](show.md) does.
- `options`'s backend/window fields (`mode`, `backend`, viewer sizing, window title)
  have no effect here — `to_string()` always produces plain text, unlike
  [`show()`](show.md)'s no-stream overload, which may resolve to a GUI/HTML viewer
  instead.
- [`info_string()`](info_string.md) is the analogous method for the structural
  summary view (dtypes, memory, null counts) instead of the full data table.

## Parameters

**options** (`const display::DisplayOptions&`, default `{}`)

Rendering options — terminal width/height overrides, and toggles for the shape
footer (`show_shape_footer`) and the leftmost case-index column
(`show_case_index`). Backend/window-related fields on `DisplayOptions` have no
effect on this method, since it always returns plain text.

## Returns

`std::string`
    The frame's rendered box-table text, with no trailing newline.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Get the rendered text and inspect it directly.

<!-- example: table/reference/dataframe/to_string_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });

  std::string rendered = orders.to_string();
  std::cout << rendered; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | id    sales  city  
--------------------------
0    | 1     100    Accra 
1    | 2     120    Tema  
2    | 3     90     Kumasi
--------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 2

Confirm it matches `operator<<`'s output exactly.

<!-- example: table/reference/dataframe/to_string_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  std::ostringstream via_stream;
  via_stream << orders;
  std::cout << (orders.to_string() == via_stream.str()) << "\n";
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/to_string_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  DataFrame bad;
  try {
    std::string rendered = bad.to_string();
  } catch (const pluss::Error& e) {
    std::cout << "to_string: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
to_string: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::show`](show.md): prints this same rendered text as a side effect,
  rather than returning it.
- [`DataFrame::info_string`](info_string.md): the structural-summary counterpart to
  this method.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tl.html">
    <span class="label">Previous</span>
    <span class="title">tl</span>
  </a>
  <a class="next-link" href="top.html">
    <span class="label">Next</span>
    <span class="title">top</span>
  </a>
</div>


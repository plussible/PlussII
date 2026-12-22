<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c92c98fe3f4d -->

# Atlas::show

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
void pluss::table::Atlas::show(const display::DisplayOptions& options = {}) const
void pluss::table::Atlas::show(std::ostream& os, const display::DisplayOptions& options = {}) const
```

## What It Does

Shows the atlas. With an output stream it writes the facts about the atlas to that stream. With none it opens the viewer, one frame at a time, or an inline grid in a notebook, and writes the same text to standard output only when no window is available.

## Parameters

| Parameter | Meaning |
|---|---|
| `os` | The output stream to write the text to; without it the viewer is used. |
| `options` | A `pluss::table::display::DisplayOptions`; its fields are described on [`to_string`](to_string.md). |

## Returns

Nothing (`void`).

## Errors

Raises `pluss::Error` when the atlas was declared without a value.

## Practical Examples

### Example 1

Write the text to standard output.

<!-- example: table/reference/atlas/show_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Shelf(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  data.show(std::cout);
  return 0;
}
```

Output

```text
========================================================================================================================
Atlas
------------------------------------------------------------------------------------------------------------------------
fact          | value
------------------------------------------------------------------------------------------------------------------------
depth         | 2 frames
cases         | 3 each
features      | 2 each
feature names | the same in every frame
ptypes        | Series × 4
depth labels  | none
========================================================================================================================
```
<!-- /example -->

### Example 2

A stream and options together.

<!-- example: table/reference/atlas/show_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Shelf(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  pluss::table::display::DisplayOptions options;
  data.show(std::cout, options);
  return 0;
}
```

Output

```text
========================================================================================================================
Atlas
------------------------------------------------------------------------------------------------------------------------
fact          | value
------------------------------------------------------------------------------------------------------------------------
depth         | 2 frames
cases         | 3 each
features      | 2 each
feature names | the same in every frame
ptypes        | Series × 4
depth labels  | none
========================================================================================================================
```
<!-- /example -->

### Example 3

Write to any output stream, here a string buffer.

<!-- example: table/reference/atlas/show_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <sstream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Shelf(pluss::make_series({40.0, 50.0, 60.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Shelf(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Shelf(pluss::make_note({"mon", "tue", "wed"})));
  std::ostringstream text;
  data.show(text);
  std::cout << text.str().size() << "\n";
  return 0;
}
```

Output

```text
684
```
<!-- /example -->

### Example 4

An atlas declared without a value shows as undefined.

<!-- example: table/reference/atlas/show_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  data.show(std::cout);
  std::cout << "\n";
  return 0;
}
```

Output

```text
table::Atlas <undefined>
```
<!-- /example -->

## See Also

- [`to_string`](to_string.md): the text as a string

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="scribbelize.html">
    <span class="label">Previous</span>
    <span class="title">scribbelize</span>
  </a>
  <a class="next-link" href="slice_frames.html">
    <span class="label">Next</span>
    <span class="title">slice_frames</span>
  </a>
</div>

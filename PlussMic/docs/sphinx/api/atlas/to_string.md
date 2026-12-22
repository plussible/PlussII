<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 14cfaba3a439 -->

# Atlas::to_string

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
std::string pluss::table::Atlas::to_string(const display::DisplayOptions& options = {}) const
```

## What It Does

Gives the atlas as text: a table of facts about it, namely the depth, the cases and features of each frame, the feature names, the types and the depth labels. `operator<<` writes the same text followed by a line break.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | A `pluss::table::display::DisplayOptions`. It sets the look of the viewer window; the text of the facts is the same whatever it holds. |

## Returns

A `std::string`.

## Errors

None: an atlas declared without a value gives the text of an undefined atlas.

## Practical Examples

### Example 1

The text of a two-date atlas.

<!-- example: table/reference/atlas/to_string_1.cpp -->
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
  std::cout << data.to_string() << "\n";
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

`operator<<` writes the same text followed by a line break.

<!-- example: table/reference/atlas/to_string_2.cpp -->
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
  });
  std::ostringstream text;
  text << data;
  std::cout << std::boolalpha << (text.str() == data.to_string() + "\n") << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 3

A labelled atlas.

<!-- example: table/reference/atlas/to_string_3.cpp -->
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
      DataFrame({{"score", Shelf(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Shelf(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Shelf(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << data.to_string() << "\n";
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
depth         | 3 frames
cases         | 3 each
features      | 2 each
feature names | the same in every frame
ptypes        | Series × 6
depth labels  | Note: mon to wed
========================================================================================================================
```
<!-- /example -->

### Example 4

An atlas with no frames.

<!-- example: table/reference/atlas/to_string_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;

int main() {
  const auto data = Atlas(std::vector<DataFrame>{});
  std::cout << data.to_string() << "\n";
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
depth         | 0 frames
cases         | none
features      | none
feature names | none
ptypes        | none
depth labels  | none
========================================================================================================================
```
<!-- /example -->

### Example 5

Options given explicitly: the default options give the same text.

<!-- example: table/reference/atlas/to_string_5.cpp -->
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
  std::cout << std::boolalpha << (data.to_string(options) == data.to_string()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 6

An atlas declared without a value gives the text of an undefined atlas.

<!-- example: table/reference/atlas/to_string_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  std::cout << data.to_string() << "\n";
  return 0;
}
```

Output

```text
table::Atlas <undefined>
```
<!-- /example -->

## See Also

- [`show`](show.md): write to a stream or open the viewer

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tl.html">
    <span class="label">Previous</span>
    <span class="title">tl</span>
  </a>
  <a class="next-link" href="ts.html">
    <span class="label">Next</span>
    <span class="title">ts</span>
  </a>
</div>

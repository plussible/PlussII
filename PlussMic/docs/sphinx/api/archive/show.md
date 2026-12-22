<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 273d577926cc -->

# Archive::show

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
void pluss::kindle::Archive::show(std::ostream& os) const
void pluss::kindle::Archive::show() const
```

## What It Does

Shows the archive. With a stream it writes the text to that stream. With no stream it opens the viewer, one catalog at a time as a ragged grid, or an inline grid in a notebook, and writes the text to standard output only when no window is available.

## Parameters

| Parameter | Meaning |
|---|---|
| `os` | The stream to write the text to; without it the viewer is used. |

## Returns

Nothing (`void`).

## Errors

Raises `pluss::Error` when the archive was declared without a value.

## Practical Examples

### Example 1

Write the text to standard output.

<!-- example: kindle/reference/archive/show_1.cpp -->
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
  data.show(std::cout);
  return 0;
}
```

Output

```text
========================================================================================================================
Archive
------------------------------------------------------------------------------------------------------------------------
fact            | value
------------------------------------------------------------------------------------------------------------------------
depth           | 2 catalogs
keys            | 2 each
entries per key | 3 each
key names       | the same in every catalog
ptypes          | Series × 4
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 2

With no stream the viewer opens.

<!-- example: kindle/reference/archive/show_2.cpp -->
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
  data.show();
  return 0;
}
```

Output

```text

```
<!-- /example -->

### Example 3

Write to any stream, here a string buffer.

<!-- example: kindle/reference/archive/show_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <sstream>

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
  std::ostringstream text;
  data.show(text);
  std::cout << text.str().size() << "\n";
  return 0;
}
```

Output

```text
698
```
<!-- /example -->

### Example 4

An error: an archive declared without a value cannot be shown.

<!-- example: kindle/reference/archive/show_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    data.show(std::cout);
  } catch (const pluss::Error& e) {
    std::cout << "show: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
kindle::Archive <undefined>
```
<!-- /example -->

## See Also

- [`to_string`](to_string.md): the text as a string

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="shape.html">
    <span class="label">Previous</span>
    <span class="title">shape</span>
  </a>
  <a class="next-link" href="size.html">
    <span class="label">Next</span>
    <span class="title">size</span>
  </a>
</div>

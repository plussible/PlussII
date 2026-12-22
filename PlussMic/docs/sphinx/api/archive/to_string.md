<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: adfc335854d0 -->

# Archive::to_string

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
std::string pluss::kindle::Archive::to_string() const
```

## What It Does

Gives the archive as text: a header with the depth, shape and keys and a preview of each catalog. It is what `operator<<` prints.

## Parameters

None.

## Returns

A `std::string`.

## Errors

Raises `pluss::Error` when the archive was declared without a value.

## Practical Examples

### Example 1

The text of a two-date archive.

<!-- example: kindle/reference/archive/to_string_1.cpp -->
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
  std::cout << data.to_string() << "\n";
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

The text agrees with `operator<<`.

<!-- example: kindle/reference/archive/to_string_2.cpp -->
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
  });
  std::ostringstream text;
  text << data;
  std::cout << std::boolalpha << (text.str() == data.to_string()) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 3

A labelled archive.

<!-- example: kindle/reference/archive/to_string_3.cpp -->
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
      Catalog({{"score", Stream(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Stream(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Stream(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << data.to_string() << "\n";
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
depth           | 3 catalogs
keys            | 2 each
entries per key | 3 each
key names       | the same in every catalog
ptypes          | Series × 6
depth labels    | mon to wed
========================================================================================================================
```
<!-- /example -->

### Example 4

An archive with no catalogs.

<!-- example: kindle/reference/archive/to_string_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;

int main() {
  const auto data = Archive(std::vector<Catalog>{});
  std::cout << data.to_string() << "\n";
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
depth           | 0 catalogs
keys            | none
entries per key | none
key names       | none
ptypes          | none
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: an archive declared without a value has no text.

<!-- example: kindle/reference/archive/to_string_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "to_string: " << e.message() << "\n";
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

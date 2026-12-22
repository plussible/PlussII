<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5fa93610e08b -->

# Archive::scribbelize

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::kindle::Archive::scribbelize() const
```

## What It Does

Converts the archive to an `Axel`, the stack of registries: each catalog becomes a `Registry`, and the depth labels carry over. It is the move from the kindle layer (streams, catalogs) to the scribble layer (slots, registries) of the same data.

## Parameters

None.

## Returns

A `pluss::scribble::Axel`.

## Errors

Raises `pluss::Error` when the archive was declared without a value.

## Practical Examples

### Example 1

Convert two dates.

<!-- example: kindle/reference/archive/scribbelize_1.cpp -->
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
  std::cout << data.scribbelize() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Axel
------------------------------------------------------------------------------------------------------------------------
fact             | value
------------------------------------------------------------------------------------------------------------------------
depth            | 2 registries
fields           | 2 each
states per field | 3 each
field names      | the same in every registry
ptypes           | Series × 4
depth labels     | none
========================================================================================================================
```
<!-- /example -->

### Example 2

The depth labels are carried.

<!-- example: kindle/reference/archive/scribbelize_2.cpp -->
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
  std::cout << data.scribbelize() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Axel
------------------------------------------------------------------------------------------------------------------------
fact             | value
------------------------------------------------------------------------------------------------------------------------
depth            | 3 registries
fields           | 2 each
states per field | 3 each
field names      | the same in every registry
ptypes           | Series × 6
depth labels     | mon to wed
========================================================================================================================
```
<!-- /example -->

### Example 3

Ragged catalogs stay ragged: no padding is added.

<!-- example: kindle/reference/archive/scribbelize_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0}))}}),
  });
  std::cout << data.scribbelize() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Axel
------------------------------------------------------------------------------------------------------------------------
fact             | value
------------------------------------------------------------------------------------------------------------------------
depth            | 2 registries
fields           | 2 each
states per field | 2 to 3 (10 in all)
field names      | the same in every registry
ptypes           | Series × 4
depth labels     | none
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/scribbelize_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.scribbelize() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "scribbelize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
scribbelize: Archive::scribbelize: archive undefined
```
<!-- /example -->

## See Also

- [`tabelize`](tabelize.md): convert to an `Atlas`

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rename.html">
    <span class="label">Previous</span>
    <span class="title">rename</span>
  </a>
  <a class="next-link" href="shape.html">
    <span class="label">Next</span>
    <span class="title">shape</span>
  </a>
</div>

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9cced71ef9c5 -->

# Archive::astype

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::Archive::astype(pluss::codem::ScalarType dtype) const
```

## What It Does

Converts every key of every catalog to another number type. A key of text is read as numbers, and a text that is not a number becomes a missing value.

## Parameters

| Parameter | Meaning |
|---|---|
| `dtype` | The number type to convert to, a `pluss::codem::ScalarType` such as `Int64`, `Float32` or `Float64`. |

## Returns

An `Archive` of the same depth with the numbers in the new type.

## Errors

Raises `pluss::Error` when the archive was declared without a value.

## Practical Examples

### Example 1

To whole numbers.

<!-- example: kindle/reference/archive/astype_1.cpp -->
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
  const auto converted = data.astype(pluss::codem::ScalarType::Int64);
  std::cout << converted.catalog(0).dtypes() << "\n";
  return 0;
}
```

Output

```text
 score  Series<int64>
visits  Series<int64>
ptype: Note
```
<!-- /example -->

### Example 2

To single precision.

<!-- example: kindle/reference/archive/astype_2.cpp -->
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
  const auto converted = data.astype(pluss::codem::ScalarType::Float32);
  std::cout << converted.catalog(1).dtypes() << "\n";
  return 0;
}
```

Output

```text
 score  Series<float32>
visits  Series<float32>
ptype: Note
```
<!-- /example -->

### Example 3

A key of text is read as numbers; text that is not a number becomes missing.

<!-- example: kindle/reference/archive/astype_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"code", Stream(pluss::make_note({"12", "Accra"}))}, {"score", Stream(pluss::make_series({1.5, 2.5}))}}),
  });
  const auto converted = data.astype(pluss::codem::ScalarType::Int32);
  std::cout << converted.catalog(0).dtypes() << "\n";
  std::cout << converted.catalog(0).keys("code").invalid() << "\n";
  return 0;
}
```

Output

```text
 code  Series<int32>
score  Series<int32>
ptype: Note

0  false
1  true
ptype: Series
```
<!-- /example -->

### Example 4

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/astype_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.astype(pluss::codem::ScalarType::Int64) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "astype: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
astype: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`cast`](cast.md): read text as numbers or times

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="aggregate_depth.html">
    <span class="label">Previous</span>
    <span class="title">aggregate_depth</span>
  </a>
  <a class="next-link" href="bfill.html">
    <span class="label">Next</span>
    <span class="title">bfill</span>
  </a>
</div>

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 58cbd65b3e34 -->

# Catalog::repeated

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Catalog::repeated() const
```

## What It Does

Marks every row that has an equal row elsewhere in the catalog, the first of a set included.

## Parameters

None.

## Returns

A `Stream` of true and false, one for each row.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Mark every row that has an equal row anywhere.

<!-- example: kindle/reference/catalog/repeated_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Ho", "Tema"}))},
      {"score", Stream(pluss::make_series({1.0, 2.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.repeated() << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  true
3  false
4  true
Name: repeated, ptype: Series
```
<!-- /example -->

### Example 2

No repeats, nothing marked.

<!-- example: kindle/reference/catalog/repeated_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.repeated() << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  false
3  false
4  false
Name: repeated, ptype: Series
```
<!-- /example -->

### Example 3

A ragged catalog.

<!-- example: kindle/reference/catalog/repeated_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))},
  });
  std::cout << data.repeated() << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  false
3  false
4  false
Name: repeated, ptype: Series
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/repeated_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.repeated() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "repeated: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
repeated: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`duplicated`](duplicated.md): leave one of each set unmarked
- [`drop_duplicates`](drop_duplicates.md): remove them

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="reorder.html">
    <span class="label">Previous</span>
    <span class="title">reorder</span>
  </a>
  <a class="next-link" href="replace.html">
    <span class="label">Next</span>
    <span class="title">replace</span>
  </a>
</div>

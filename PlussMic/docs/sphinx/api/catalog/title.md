<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: bd0cbf245caf -->

# Catalog::title

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
std::string pluss::kindle::Catalog::title() const
pluss::kindle::Catalog pluss::kindle::Catalog::title(std::string title) const
```

## What It Does

Reads the display title, or gives a copy with a new one. The title is shown when the catalog is displayed and is kept by copies.

## Parameters

| Parameter | Meaning |
|---|---|
| `title` | The new title; an empty text clears it. |

## Returns

The title as text, or a new `Catalog` with the title set.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

A catalog starts without a title.

<!-- example: kindle/reference/catalog/title_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << "[" << data.title() << "]\n";
  return 0;
}
```

Output

```text
[]
```
<!-- /example -->

### Example 2

Give it a title; the call returns a new catalog.

<!-- example: kindle/reference/catalog/title_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto named = data.title("Sales");
  std::cout << named.title() << "\n";
  std::cout << "[" << data.title() << "]\n";
  return 0;
}
```

Output

```text
Sales
[]
```
<!-- /example -->

### Example 3

The title is kept by copies.

<!-- example: kindle/reference/catalog/title_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto copy = data.title("Sales").copy();
  std::cout << copy.title() << "\n";
  return 0;
}
```

Output

```text
Sales
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/title_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.title("Sales") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "title: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
title: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`title_`](title_.md): set it in place
- [`show`](show.md): print the catalog

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tfidf.html">
    <span class="label">Previous</span>
    <span class="title">tfidf</span>
  </a>
  <a class="next-link" href="title_.html">
    <span class="label">Next</span>
    <span class="title">title_</span>
  </a>
</div>

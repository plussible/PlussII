<!-- pluss-hand-authored -->

# Locus::empty

[Back to Locus API Reference](../../locus_api_reference)

## Signature

```cpp
bool pluss::bundle::Locus::empty() const
```

## What It Does

Tells whether the workspace holds no tables. Relationships and metadata do not count: a workspace is empty exactly when [`ntables`](ntables.md) is 0.

## Parameters

None.

## Returns

A `bool`: true when there are no tables.

## Errors

Does not raise: a workspace without a value is empty.

## Practical Examples

### Example 1

A workspace with two tables is not empty.

<!-- example: bundle/reference/locus/empty_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"customers", Catalog({{"customer_id", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Stream(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", Catalog({{"order_id", Stream(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Stream(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Stream(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  std::cout << std::boolalpha << (data.empty()) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 2

A workspace built from no tables is empty.

<!-- example: bundle/reference/locus/empty_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;

int main() {
  const auto data = Locus(std::vector<std::pair<std::string, Catalog>>{});
  std::cout << std::boolalpha << (data.empty()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 3

Dropping every table leaves it empty.

<!-- example: bundle/reference/locus/empty_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"customers", Catalog({{"customer_id", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Stream(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", Catalog({{"order_id", Stream(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Stream(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Stream(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  std::cout << std::boolalpha << (data.drop({"customers", "orders"}).empty()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 4

A workspace without a value is empty.

<!-- example: bundle/reference/locus/empty_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Locus({
      {"customers", Catalog({{"customer_id", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Stream(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", Catalog({{"order_id", Stream(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Stream(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Stream(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  const auto taken = std::move(data);
  std::cout << std::boolalpha << (data.empty()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

## See Also

- [`ntables`](ntables.md): the count behind it
- [`defined`](defined.md): whether a value is present

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="duplicates.html">
    <span class="label">Previous</span>
    <span class="title">duplicates</span>
  </a>
  <a class="next-link" href="fillinf.html">
    <span class="label">Next</span>
    <span class="title">fillinf</span>
  </a>
</div>

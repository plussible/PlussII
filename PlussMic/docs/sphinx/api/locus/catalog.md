<!-- pluss-hand-authored -->

# Locus::catalog

[Back to Locus API Reference](../../locus_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::bundle::Locus::catalog(std::string_view name) const
pluss::kindle::Catalog pluss::bundle::Locus::catalog(std::int64_t index) const
```

## What It Does

Gives one table, by name or by position. The name form raises when no table has that name; the position form counts from 0, and a negative position counts from the end.

## Parameters

| Parameter | Meaning |
|---|---|
| `name` | The table name. |
| `index` | The table position, from 0; negative counts from the end. |

## Returns

The `Catalog` of that table.

## Errors

Raises `pluss::Error` when the name is not in the workspace, when the position is outside it, and when the workspace was declared without a value.

## Practical Examples

### Example 1

A table by name.

<!-- example: bundle/reference/locus/catalog_1.cpp -->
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
  std::cout << data.catalog("orders").maxentries() << "\n";
  return 0;
}
```

Output

```text
4
```
<!-- /example -->

### Example 2

A table by position.

<!-- example: bundle/reference/locus/catalog_2.cpp -->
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
  std::cout << data.catalog(0).keys().front() << "\n";
  return 0;
}
```

Output

```text
customer_id
```
<!-- /example -->

### Example 3

A negative position counts from the end.

<!-- example: bundle/reference/locus/catalog_3.cpp -->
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
  std::cout << data.catalog(-1).keys().front() << "\n";
  return 0;
}
```

Output

```text
order_id
```
<!-- /example -->

### Example 4

The result is an ordinary `Catalog`, so its own methods apply.

<!-- example: bundle/reference/locus/catalog_4.cpp -->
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
  std::cout << data.catalog("orders").nkeys() << "\n";
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 5

An error: a name that is not there.

<!-- example: bundle/reference/locus/catalog_5.cpp -->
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
  try {
    std::cout << data.catalog("items") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "catalog: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
catalog: Locus::catalog: unknown catalog 'items'
```
<!-- /example -->

### Example 6

An error: a position outside the workspace.

<!-- example: bundle/reference/locus/catalog_6.cpp -->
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
  try {
    std::cout << data.catalog(5) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "catalog: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
catalog: Locus::catalog: index 5 out of range for 2 tables
```
<!-- /example -->

### Example 7

An error: a workspace without a value cannot be used.

<!-- example: bundle/reference/locus/catalog_7.cpp -->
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
  try {
    std::cout << data.catalog("orders") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "catalog: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
catalog: Locus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`get`](get.md): the same lookup that returns nothing instead of raising
- [`catalogs`](catalogs.md): every table

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="cache_stats.html">
    <span class="label">Previous</span>
    <span class="title">cache_stats</span>
  </a>
  <a class="next-link" href="catalogs.html">
    <span class="label">Next</span>
    <span class="title">catalogs</span>
  </a>
</div>

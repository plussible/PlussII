<!-- pluss-hand-authored -->

# Locus::inject, Locus::inject_

[Back to Locus API Reference](../../locus_api_reference)

## Signature

```cpp
pluss::bundle::Locus pluss::bundle::Locus::inject(std::string_view name, const pluss::kindle::Catalog& value) const
pluss::bundle::Locus pluss::bundle::Locus::inject(std::initializer_list<std::pair<std::string_view, pluss::kindle::Catalog>> catalogs) const
pluss::bundle::Locus pluss::bundle::Locus::inject(const pluss::kindle::Archive& archive) const
pluss::bundle::Locus& pluss::bundle::Locus::inject_(std::string_view name, const pluss::kindle::Catalog& value)
pluss::bundle::Locus& pluss::bundle::Locus::inject_(std::initializer_list<std::pair<std::string_view, pluss::kindle::Catalog>> catalogs)
pluss::bundle::Locus& pluss::bundle::Locus::inject_(const pluss::kindle::Archive& archive)
```

## What It Does

Adds tables to the workspace. `inject` returns a new workspace and leaves this one as it was; `inject_` changes this workspace in place and returns it. A table can be added under a name, as a brace list of name and table pairs, or as an `Archive`, whose catalogs are named by its depth labels when they are text and by generated names (`catalog_0`, `catalog_1`, ...) when they are not. A name that is already taken is replaced: `inject` and [`with`](with.md) are the same operation under two names.

## Parameters

| Parameter | Meaning |
|---|---|
| `name` | The name for the new table. |
| `catalogs` | A brace list of `{name, table}` pairs. |
| `archive` | An `Archive` whose catalogs are added. |

## Returns

A `Locus` with the tables added (`inject`), or a reference to this workspace (`inject_`).

## Errors

Raises `pluss::Error` when a name is empty, when a table is not defined, and when the workspace was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

One table under a name.

<!-- example: bundle/reference/locus/inject_1.cpp -->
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
  {
    const auto kept = data.inject("items", Catalog({{"item", Stream(pluss::make_note({"pen", "ink"}))}, {"price", Stream(pluss::make_series({2.0, 5.0}))}}));
    for (const auto& key : kept.keys()) std::cout << key << "\n";
  }
  return 0;
}
```

Output

```text
customers
orders
items
```
<!-- /example -->

### Example 2

Several tables as name and table pairs.

<!-- example: bundle/reference/locus/inject_2.cpp -->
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
  {
    const auto kept = data.inject({{"items", Catalog({{"item", Stream(pluss::make_note({"pen", "ink"}))}, {"price", Stream(pluss::make_series({2.0, 5.0}))}})}, {"cities", Catalog({{"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Stream(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}})}});
    for (const auto& key : kept.keys()) std::cout << key << "\n";
  }
  return 0;
}
```

Output

```text
customers
orders
items
cities
```
<!-- /example -->

### Example 3

An archive with text depth labels adds one table for each catalog, named by the labels.

<!-- example: bundle/reference/locus/inject_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;
using pluss::kindle::Archive;

int main() {
  const auto data = Locus({
      {"customers", Catalog({{"customer_id", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Stream(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", Catalog({{"order_id", Stream(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Stream(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Stream(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  const auto archive = pluss::kindle::Archive({
      Catalog({{"a", Stream(pluss::make_series({1.0, 2.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({3.0, 4.0}))}}),
  }, Stream(pluss::make_note({"mon", "tue"})));
  {
    const auto kept = data.inject(archive);
    for (const auto& key : kept.keys()) std::cout << key << "\n";
  }
  return 0;
}
```

Output

```text
customers
orders
mon
tue
```
<!-- /example -->

### Example 4

An archive without labels gets generated names.

<!-- example: bundle/reference/locus/inject_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;
using pluss::kindle::Archive;

int main() {
  const auto data = Locus({
      {"customers", Catalog({{"customer_id", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Stream(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", Catalog({{"order_id", Stream(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Stream(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Stream(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  const auto archive = pluss::kindle::Archive({
      Catalog({{"a", Stream(pluss::make_series({1.0, 2.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({3.0, 4.0}))}}),
  });
  {
    const auto kept = data.inject(archive);
    for (const auto& key : kept.keys()) std::cout << key << "\n";
  }
  return 0;
}
```

Output

```text
customers
orders
catalog_0
catalog_1
```
<!-- /example -->

### Example 5

In place with `inject_`: the workspace itself grows.

<!-- example: bundle/reference/locus/inject_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Locus({
      {"customers", Catalog({{"customer_id", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Stream(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
  });
  data.inject_("orders", Catalog({{"order_id", Stream(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Stream(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Stream(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}}));
  {
    const auto kept = data;
    for (const auto& key : kept.keys()) std::cout << key << "\n";
  }
  return 0;
}
```

Output

```text
customers
orders
```
<!-- /example -->

### Example 6

The original is untouched by `inject`.

<!-- example: bundle/reference/locus/inject_6.cpp -->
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
  const auto bigger = data.inject("items", Catalog({{"item", Stream(pluss::make_note({"pen", "ink"}))}, {"price", Stream(pluss::make_series({2.0, 5.0}))}}));
  std::cout << data.ntables() << "\n";
  std::cout << bigger.ntables() << "\n";
  return 0;
}
```

Output

```text
2
3
```
<!-- /example -->

### Example 7

A name that is already taken is replaced.

<!-- example: bundle/reference/locus/inject_7.cpp -->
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
  const auto changed = data.inject("orders", Catalog({{"item", Stream(pluss::make_note({"pen", "ink"}))}, {"price", Stream(pluss::make_series({2.0, 5.0}))}}));
  std::cout << changed.ntables() << "\n";
  std::cout << changed.catalog("orders").nkeys() << "\n";
  return 0;
}
```

Output

```text
2
2
```
<!-- /example -->

### Example 8

An error: the name is empty.

<!-- example: bundle/reference/locus/inject_8.cpp -->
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
    std::cout << data.inject("", Catalog({{"item", Stream(pluss::make_note({"pen", "ink"}))}, {"price", Stream(pluss::make_series({2.0, 5.0}))}})).ntables() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "inject: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
inject: Locus::inject: catalog name cannot be empty
```
<!-- /example -->

### Example 9

An error: a workspace without a value cannot be used.

<!-- example: bundle/reference/locus/inject_9.cpp -->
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
    std::cout << data.inject("items", Catalog({{"item", Stream(pluss::make_note({"pen", "ink"}))}, {"price", Stream(pluss::make_series({2.0, 5.0}))}})).ntables() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "inject: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
inject: Locus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`with`](with.md): the same operation under another name
- [`without`](without.md): remove a table
- [`from_archive`](from_archive.md): start a workspace from an archive

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="head.html">
    <span class="label">Previous</span>
    <span class="title">head</span>
  </a>
  <a class="next-link" href="invalid.html">
    <span class="label">Next</span>
    <span class="title">invalid</span>
  </a>
</div>

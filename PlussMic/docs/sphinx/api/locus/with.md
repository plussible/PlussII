<!-- pluss-hand-authored -->

# Locus::with, Locus::with_

[Back to Locus API Reference](../../locus_api_reference)

## Signature

```cpp
pluss::bundle::Locus pluss::bundle::Locus::with(std::string_view name, const pluss::kindle::Catalog& value) const
pluss::bundle::Locus& pluss::bundle::Locus::with_(std::string_view name, const pluss::kindle::Catalog& value)
```

## What It Does

Adds a table under a name, or replaces the table that has that name. `with` returns a new workspace and leaves this one as it was; `with_` changes this workspace in place and returns it. Links that name the table stay in place and are checked against the new data by [`audit`](audit.md).

## Parameters

| Parameter | Meaning |
|---|---|
| `name` | The table name. |
| `value` | The table to put there. |

## Returns

A `Locus` with the table added or replaced (`with`), or a reference to this workspace (`with_`).

## Errors

Raises `pluss::Error` when the name is empty, when the table is not defined, and when the workspace was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Add a table that is not there.

<!-- example: bundle/reference/locus/with_1.cpp -->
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
    const auto kept = data.with("items", Catalog({{"item", Stream(pluss::make_note({"pen", "ink"}))}, {"price", Stream(pluss::make_series({2.0, 5.0}))}}));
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

Replace a table that is there.

<!-- example: bundle/reference/locus/with_2.cpp -->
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
  const auto changed = data.with("orders", Catalog({{"item", Stream(pluss::make_note({"pen", "ink"}))}, {"price", Stream(pluss::make_series({2.0, 5.0}))}}));
  {
    const auto kept = changed;
    for (const auto& key : kept.keys()) std::cout << key << "\n";
  }
  std::cout << changed.catalog("orders").nkeys() << "\n";
  return 0;
}
```

Output

```text
customers
orders
2
```
<!-- /example -->

### Example 3

The original is untouched by `with`.

<!-- example: bundle/reference/locus/with_3.cpp -->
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
  const auto bigger = data.with("items", Catalog({{"item", Stream(pluss::make_note({"pen", "ink"}))}, {"price", Stream(pluss::make_series({2.0, 5.0}))}}));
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

### Example 4

In place with `with_`.

<!-- example: bundle/reference/locus/with_4.cpp -->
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
  data.with_("orders", Catalog({{"order_id", Stream(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Stream(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Stream(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}}));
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

### Example 5

A link stays in place when its table is replaced, and the audit says whether it still holds.

<!-- example: bundle/reference/locus/with_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;
namespace locus = pluss::bundle::locus;

int main() {
  const auto base = Locus({
      {"customers", Catalog({{"customer_id", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Stream(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", Catalog({{"order_id", Stream(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Stream(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Stream(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
      {"cities", Catalog({{"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Stream(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}})},
  });
  locus::TableMeta customers_meta;
  customers_meta.grain = "one record per customer";
  customers_meta.primary_key = {"customer_id"};
  locus::TableMeta orders_meta;
  orders_meta.grain = "one record per order";
  orders_meta.primary_key = {"order_id"};
  locus::TableMeta cities_meta;
  cities_meta.grain = "one record per city";
  cities_meta.primary_key = {"city"};
  locus::Relationship orders_customers;
  orders_customers.name = "orders_customers";
  orders_customers.left_table = "orders";
  orders_customers.right_table = "customers";
  orders_customers.keys = {{"customer_id", "customer_id"}};
  orders_customers.cardinality = locus::RelationshipCardinality::ManyToOne;
  orders_customers.left_optional = true;
  locus::Relationship customers_cities;
  customers_cities.name = "customers_cities";
  customers_cities.left_table = "customers";
  customers_cities.right_table = "cities";
  customers_cities.keys = {{"city", "city"}};
  customers_cities.cardinality = locus::RelationshipCardinality::ManyToOne;
  const auto data = base.meta("customers", customers_meta).meta("orders", orders_meta).meta("cities", cities_meta).add_relationships({orders_customers, customers_cities});
  const auto changed = data.with("customers", Catalog({{"customer_id", Stream(pluss::make_series({1.0, 7.0, 8.0}))}, {"name", Stream(pluss::make_note({"Ada", "Gus", "Hal"}))}, {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}}));
  std::cout << changed.nrelationships() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 6

An error: the name is empty.

<!-- example: bundle/reference/locus/with_6.cpp -->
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
    std::cout << data.with("", Catalog({{"item", Stream(pluss::make_note({"pen", "ink"}))}, {"price", Stream(pluss::make_series({2.0, 5.0}))}})).ntables() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "with: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
with: Locus::with: catalog name cannot be empty
```
<!-- /example -->

### Example 7

An error: a workspace without a value cannot be used.

<!-- example: bundle/reference/locus/with_7.cpp -->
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
    std::cout << data.with("items", Catalog({{"item", Stream(pluss::make_note({"pen", "ink"}))}, {"price", Stream(pluss::make_series({2.0, 5.0}))}})).ntables() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "with: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
with: Locus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`inject`](inject.md): the same operation under another name
- [`apply`](apply.md): replace a table by a function of it
- [`without`](without.md): remove a table

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="validate_relationship.html">
    <span class="label">Previous</span>
    <span class="title">validate_relationship</span>
  </a>
  <a class="next-link" href="with_policy.html">
    <span class="label">Next</span>
    <span class="title">with_policy</span>
  </a>
</div>

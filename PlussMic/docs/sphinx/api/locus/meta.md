<!-- pluss-hand-authored -->

# Locus::meta, Locus::meta_

[Back to Locus API Reference](../../locus_api_reference)

## Signature

```cpp
std::optional<pluss::bundle::locus::TableMeta> pluss::bundle::Locus::meta(std::string_view name) const
pluss::bundle::Locus pluss::bundle::Locus::meta(std::string_view name, const pluss::bundle::locus::TableMeta& value) const
pluss::bundle::Locus& pluss::bundle::Locus::meta_(std::string_view name, const pluss::bundle::locus::TableMeta& value)
```

## What It Does

Reads or declares the metadata of one table. With only a name it reads (the same as [`table_meta`](table_meta.md)); with a name and a `TableMeta` it declares. `meta` returns a new workspace and leaves this one as it was; `meta_` changes this workspace in place and returns it. Declaring again replaces the earlier metadata of that table.

## Parameters

| Parameter | Meaning |
|---|---|
| `name` | The table. |
| `value` | The `TableMeta` to declare. |

### TableMeta

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `grain` | ``std::optional<std::string>`` | `empty` | What one record of the table stands for, in words. Used in messages and summaries. |
| `primary_key` | ``std::vector<std::string>`` | `empty` | The streams that identify a record. [`validate_keys`](validate_keys.md) and [`grain_audit`](grain_audit.md) read it, and a pull that aggregates reads it to group the related records under the root. |
| `candidate_keys` | ``std::vector<std::vector<std::string>>`` | `empty` | Other sets of streams that could identify a record. |
| `time_field` | ``std::optional<std::string>`` | `empty` | The stream that holds the time of each record. |
| `source` | ``std::optional<std::string>`` | `empty` | Where the table came from. |

## Returns

The `TableMeta` as a `std::optional` for the reading form; a `Locus` with the metadata declared for `meta`; a reference to this workspace for `meta_`.

## Errors

Raises `pluss::Error` when the name is not a table of the workspace (declaring), and when the workspace was declared without a value, or its value was moved to another variable. Reading with a name never raises for an unknown table: it gives an empty optional.

## Practical Examples

### Example 1

Read the metadata of a table.

<!-- example: bundle/reference/locus/meta_1.cpp -->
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
  const auto data = base.meta("customers", customers_meta).meta("orders", orders_meta).meta("cities", cities_meta);
  std::cout << std::boolalpha << (data.meta("orders").has_value()) << "\n";
  std::cout << *data.meta("orders")->grain << "\n";
  return 0;
}
```

Output

```text
true
one record per order
```
<!-- /example -->

### Example 2

Declare one table.

<!-- example: bundle/reference/locus/meta_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;
namespace locus = pluss::bundle::locus;

int main() {
  const auto data = Locus({
      {"customers", Catalog({{"customer_id", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Stream(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", Catalog({{"order_id", Stream(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Stream(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Stream(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  locus::TableMeta orders_meta;
  orders_meta.grain = "one row per item";
  orders_meta.primary_key = {"customer_id"};
  const auto declared = data.meta("orders", orders_meta);
  std::cout << std::boolalpha << (declared.has_meta("orders")) << "\n";
  std::cout << *declared.table_meta("orders")->grain << "\n";
  return 0;
}
```

Output

```text
true
one row per item
```
<!-- /example -->

### Example 3

Declaring again replaces the earlier metadata.

<!-- example: bundle/reference/locus/meta_3.cpp -->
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
  const auto data = base.meta("customers", customers_meta).meta("orders", orders_meta).meta("cities", cities_meta);
  locus::TableMeta again;
  again.grain = "one record per sale";
  again.primary_key = {"order_id"};
  const auto changed = data.meta("orders", again);
  std::cout << *data.meta("orders")->grain << "\n";
  std::cout << *changed.meta("orders")->grain << "\n";
  return 0;
}
```

Output

```text
one record per order
one record per sale
```
<!-- /example -->

### Example 4

The original is untouched by `meta`.

<!-- example: bundle/reference/locus/meta_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;
namespace locus = pluss::bundle::locus;

int main() {
  const auto data = Locus({
      {"customers", Catalog({{"customer_id", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Stream(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", Catalog({{"order_id", Stream(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Stream(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Stream(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  locus::TableMeta orders_meta;
  orders_meta.grain = "one row per item";
  orders_meta.primary_key = {"customer_id"};
  const auto declared = data.meta("orders", orders_meta);
  std::cout << std::boolalpha << (data.has_meta("orders")) << "\n";
  std::cout << std::boolalpha << (declared.has_meta("orders")) << "\n";
  return 0;
}
```

Output

```text
false
true
```
<!-- /example -->

### Example 5

In place with `meta_`.

<!-- example: bundle/reference/locus/meta_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;
namespace locus = pluss::bundle::locus;

int main() {
  auto data = Locus({
      {"customers", Catalog({{"customer_id", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Stream(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", Catalog({{"order_id", Stream(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Stream(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Stream(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  locus::TableMeta orders_meta;
  orders_meta.grain = "one row per item";
  orders_meta.primary_key = {"customer_id"};
  data.meta_("orders", orders_meta);
  std::cout << std::boolalpha << (data.has_meta("orders")) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 6

Reading a name that is not a table gives an empty optional.

<!-- example: bundle/reference/locus/meta_6.cpp -->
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
  std::cout << std::boolalpha << (data.meta("items").has_value()) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 7

An error: a table that is not in the workspace.

<!-- example: bundle/reference/locus/meta_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;
namespace locus = pluss::bundle::locus;

int main() {
  const auto data = Locus({
      {"customers", Catalog({{"customer_id", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Stream(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", Catalog({{"order_id", Stream(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Stream(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Stream(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  locus::TableMeta orders_meta;
  orders_meta.grain = "one row per item";
  orders_meta.primary_key = {"customer_id"};
  try {
    std::cout << std::boolalpha << (data.meta("items", orders_meta).has_meta("items")) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "meta: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
meta: Locus::meta: unknown catalog 'items'
```
<!-- /example -->

### Example 8

An error: a workspace without a value cannot be used.

<!-- example: bundle/reference/locus/meta_8.cpp -->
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
    std::cout << std::boolalpha << (data.meta("orders").has_value()) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "meta: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
meta: Locus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`table_meta`](table_meta.md): read it
- [`has_meta`](has_meta.md): only ask whether it exists
- [`link`](link.md): declare a link between two tables

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="materialize.html">
    <span class="label">Previous</span>
    <span class="title">materialize</span>
  </a>
  <a class="next-link" href="neighbors.html">
    <span class="label">Next</span>
    <span class="title">neighbors</span>
  </a>
</div>

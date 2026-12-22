<!-- pluss-hand-authored -->

# Nexus::meta, Nexus::meta_

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
std::optional<pluss::bundle::nexus::TableMeta> pluss::bundle::Nexus::meta(std::string_view key) const
pluss::bundle::Nexus pluss::bundle::Nexus::meta(std::string_view key, const pluss::bundle::nexus::TableMeta& value) const
pluss::bundle::Nexus pluss::bundle::Nexus::meta(std::initializer_list<std::pair<std::string_view, pluss::bundle::nexus::TableMeta>> values) const
pluss::bundle::Nexus pluss::bundle::Nexus::meta(const std::map<Key, pluss::bundle::nexus::TableMeta, Compare, Alloc>& values) const
pluss::bundle::Nexus pluss::bundle::Nexus::meta(const std::unordered_map<Key, pluss::bundle::nexus::TableMeta, Hash, Eq, Alloc>& values) const
pluss::bundle::Nexus& pluss::bundle::Nexus::meta_(std::string_view key, const pluss::bundle::nexus::TableMeta& value)
pluss::bundle::Nexus& pluss::bundle::Nexus::meta_(std::initializer_list<std::pair<std::string_view, pluss::bundle::nexus::TableMeta>> values)
pluss::bundle::Nexus& pluss::bundle::Nexus::meta_(const std::map<Key, pluss::bundle::nexus::TableMeta, Compare, Alloc>& values)
pluss::bundle::Nexus& pluss::bundle::Nexus::meta_(const std::unordered_map<Key, pluss::bundle::nexus::TableMeta, Hash, Eq, Alloc>& values)
```

## What It Does

Reads or declares the metadata of tables. With only a name it reads (the same as [`table_meta`](table_meta.md)); with a name and a `TableMeta` it declares one table; with a brace list of `{name, TableMeta}` pairs, a `std::map` or a `std::unordered_map` it declares several. `meta` returns a new nexus and leaves this one as it was; `meta_` changes this nexus in place and returns it. Declaring again replaces what was there.

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The table. |
| `value` | The `TableMeta` to declare. |
| `values` | A brace list, `std::map` or `std::unordered_map` from table name to `TableMeta`. |

### TableMeta

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `grain` | ``std::optional<std::string>`` | `empty` | What one case of the table stands for, in words. Used in messages and summaries. |
| `primary_key` | ``std::vector<std::string>`` | `empty` | The features that identify a case. [`validate_keys`](validate_keys.md) and [`grain_audit`](grain_audit.md) read it, and a relationship to this table reads it as the key that must be unique. |
| `candidate_keys` | ``std::vector<std::vector<std::string>>`` | `empty` | Other sets of features that could identify a case. |
| `time_field` | ``std::optional<std::string>`` | `empty` | The feature that holds the time of a case. |
| `case_labels` | ``CaseLabelPolicy`` | ``Unknown`` | How the case labels of the table are to be read: `Unknown`, `Informational` or `Semantic`. |
| `source` | ``std::optional<std::string>`` | `empty` | Where the table came from. |
| `provenance` | ``std::optional<std::string>`` | `empty` | How the table was produced. |
| `note` | ``std::optional<std::string>`` | `empty` | A free note. |

## Returns

The `TableMeta` as a `std::optional` when reading; a `Nexus` with the metadata declared (`meta`); a reference to this nexus (`meta_`).

## Errors

Raises `pluss::Error` when a name is not a table of the nexus, and when the nexus was declared without a value, or its value was moved to another variable. Reading with a name never raises for an unknown table: it gives an empty optional.

## Practical Examples

### Example 1

Read the metadata of a table.

<!-- example: bundle/reference/nexus/meta_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto base = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
      {"cities", DataFrame({{"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Shelf(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}})},
  });
  pluss::bundle::nexus::TableMeta customers_meta;
  customers_meta.grain = "one row per customer";
  customers_meta.primary_key = {"customer_id"};
  pluss::bundle::nexus::TableMeta orders_meta;
  orders_meta.grain = "one row per order";
  orders_meta.primary_key = {"order_id"};
  pluss::bundle::nexus::TableMeta cities_meta;
  cities_meta.grain = "one row per city";
  cities_meta.primary_key = {"city"};
  pluss::bundle::nexus::Relationship orders_customers;
  orders_customers.name = "orders_customers";
  orders_customers.left_table = "orders";
  orders_customers.right_table = "customers";
  orders_customers.keys = {{"customer_id", "customer_id"}};
  orders_customers.cardinality = pluss::bundle::nexus::RelationshipCardinality::ManyToOne;
  orders_customers.left_optional = true;
  pluss::bundle::nexus::Relationship customers_cities;
  customers_cities.name = "customers_cities";
  customers_cities.left_table = "customers";
  customers_cities.right_table = "cities";
  customers_cities.keys = {{"city", "city"}};
  customers_cities.cardinality = pluss::bundle::nexus::RelationshipCardinality::ManyToOne;
  const auto data = base.meta({{"customers", customers_meta}, {"orders", orders_meta}, {"cities", cities_meta}});
  std::cout << std::boolalpha << (data.meta("orders").has_value()) << "\n";
  std::cout << *data.meta("orders")->grain << "\n";
  return 0;
}
```

Output

```text
true
one row per order
```
<!-- /example -->

### Example 2

Declare one table.

<!-- example: bundle/reference/nexus/meta_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  pluss::bundle::nexus::TableMeta orders_meta;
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

Declare several with a brace list.

<!-- example: bundle/reference/nexus/meta_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  pluss::bundle::nexus::TableMeta customers_meta;
  customers_meta.primary_key = {"customer_id"};
  pluss::bundle::nexus::TableMeta orders_meta;
  orders_meta.grain = "one row per item";
  orders_meta.primary_key = {"customer_id"};
  const auto declared = data.meta({{"customers", customers_meta}, {"orders", orders_meta}});
  std::cout << std::boolalpha << (declared.has_meta("customers")) << "\n";
  std::cout << std::boolalpha << (declared.has_meta("orders")) << "\n";
  return 0;
}
```

Output

```text
true
true
```
<!-- /example -->

### Example 4

Declare several with a `std::map`.

<!-- example: bundle/reference/nexus/meta_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  pluss::bundle::nexus::TableMeta orders_meta;
  orders_meta.grain = "one row per item";
  orders_meta.primary_key = {"customer_id"};
  const std::map<std::string, pluss::bundle::nexus::TableMeta> all{{"orders", orders_meta}};
  const auto declared = data.meta(all);
  std::cout << std::boolalpha << (declared.has_meta("orders")) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 5

Declare several with a `std::unordered_map`.

<!-- example: bundle/reference/nexus/meta_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  pluss::bundle::nexus::TableMeta orders_meta;
  orders_meta.grain = "one row per item";
  orders_meta.primary_key = {"customer_id"};
  const std::unordered_map<std::string, pluss::bundle::nexus::TableMeta> all{{"orders", orders_meta}};
  const auto declared = data.meta(all);
  std::cout << std::boolalpha << (declared.has_meta("orders")) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 6

Declaring again replaces the earlier metadata.

<!-- example: bundle/reference/nexus/meta_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto base = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
      {"cities", DataFrame({{"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Shelf(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}})},
  });
  pluss::bundle::nexus::TableMeta customers_meta;
  customers_meta.grain = "one row per customer";
  customers_meta.primary_key = {"customer_id"};
  pluss::bundle::nexus::TableMeta orders_meta;
  orders_meta.grain = "one row per order";
  orders_meta.primary_key = {"order_id"};
  pluss::bundle::nexus::TableMeta cities_meta;
  cities_meta.grain = "one row per city";
  cities_meta.primary_key = {"city"};
  pluss::bundle::nexus::Relationship orders_customers;
  orders_customers.name = "orders_customers";
  orders_customers.left_table = "orders";
  orders_customers.right_table = "customers";
  orders_customers.keys = {{"customer_id", "customer_id"}};
  orders_customers.cardinality = pluss::bundle::nexus::RelationshipCardinality::ManyToOne;
  orders_customers.left_optional = true;
  pluss::bundle::nexus::Relationship customers_cities;
  customers_cities.name = "customers_cities";
  customers_cities.left_table = "customers";
  customers_cities.right_table = "cities";
  customers_cities.keys = {{"city", "city"}};
  customers_cities.cardinality = pluss::bundle::nexus::RelationshipCardinality::ManyToOne;
  const auto data = base.meta({{"customers", customers_meta}, {"orders", orders_meta}, {"cities", cities_meta}});
  pluss::bundle::nexus::TableMeta again;
  again.grain = "one row per sale";
  again.primary_key = {"order_id"};
  const auto changed = data.meta("orders", again);
  std::cout << *data.meta("orders")->grain << "\n";
  std::cout << *changed.meta("orders")->grain << "\n";
  return 0;
}
```

Output

```text
one row per order
one row per sale
```
<!-- /example -->

### Example 7

In place with `meta_`.

<!-- example: bundle/reference/nexus/meta_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  auto data = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  pluss::bundle::nexus::TableMeta orders_meta;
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

### Example 8

An error: a table that is not in the nexus.

<!-- example: bundle/reference/nexus/meta_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  pluss::bundle::nexus::TableMeta orders_meta;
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
meta: Nexus::meta: unknown table 'items'
```
<!-- /example -->

### Example 9

An error: a nexus without a value cannot be used.

<!-- example: bundle/reference/nexus/meta_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  auto data = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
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
meta: Nexus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`table_meta`](table_meta.md): read it
- [`has_meta`](has_meta.md): only ask whether it exists
- [`add_relationship`](add_relationship.md): declare a link, which needs metadata

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="materialize.html">
    <span class="label">Previous</span>
    <span class="title">materialize</span>
  </a>
  <a class="next-link" href="names.html">
    <span class="label">Next</span>
    <span class="title">names</span>
  </a>
</div>

<!-- pluss-hand-authored -->

# NexusTraverse::collect

[Back to NexusTraverse API Reference](../../nexus_traverse_api_reference)

## Signature

```cpp
pluss::table::DataFrame pluss::bundle::NexusTraverse::collect() const
```

## What It Does

Runs the traversal: starts from the first table, joins each step in order, then applies `pick`, `drop` and `name`.

## Parameters

None.

## Returns

A `DataFrame`.

## Errors

Raises `pluss::Error` when a table is not in the nexus, when no relationship path reaches a table, when a feature to pick or drop is not in the result, and when a join is refused.

## Practical Examples

### Example 1

The starting table alone.

<!-- example: bundle/reference/nexus_traverse/collect_1.cpp -->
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
  const auto data = base.meta({{"customers", customers_meta}, {"orders", orders_meta}, {"cities", cities_meta}}).add_relationships({orders_customers, customers_cities});
  std::cout << data.from("orders").collect() << "\n";
  return 0;
}
```

Output

```text
===================================
     | order_id  customer_id  total
-----------------------------------
0    | 10        1            25   
1    | 11        1            40   
2    | 12        2            15   
3    | 13        2            30   
-----------------------------------
[4 cs x 3 feat]
```
<!-- /example -->

### Example 2

Two joins, then a choice of features.

<!-- example: bundle/reference/nexus_traverse/collect_2.cpp -->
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
  const auto data = base.meta({{"customers", customers_meta}, {"orders", orders_meta}, {"cities", cities_meta}}).add_relationships({orders_customers, customers_cities});
  std::cout << data.from("orders").via("customers").via("cities").pick({"order_id", "name", "region"}).collect() << "\n";
  return 0;
}
```

Output

```text
====================================
     | order_id  name  region       
------------------------------------
0    | 10        Ada   Greater Accra
1    | 11        Ada   Greater Accra
2    | 12        Ben   Greater Accra
3    | 13        Ben   Greater Accra
------------------------------------
[4 cs x 3 feat]
```
<!-- /example -->

### Example 3

The cases of the starting table come first and keep their number.

<!-- example: bundle/reference/nexus_traverse/collect_3.cpp -->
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
  const auto data = base.meta({{"customers", customers_meta}, {"orders", orders_meta}, {"cities", cities_meta}}).add_relationships({orders_customers, customers_cities});
  std::cout << data.from("orders").via("customers").via("cities").collect().ncases() << "\n";
  return 0;
}
```

Output

```text
4
```
<!-- /example -->

### Example 4

An error: a feature to pick that is not in the result.

<!-- example: bundle/reference/nexus_traverse/collect_4.cpp -->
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
  const auto data = base.meta({{"customers", customers_meta}, {"orders", orders_meta}, {"cities", cities_meta}}).add_relationships({orders_customers, customers_cities});
  try {
    std::cout << data.from("orders").via("customers").pick({"nope"}).collect() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "collect: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
collect: NexusTraverse::pick: unknown column 'nope'
```
<!-- /example -->

### Example 5

An error: a table that is not in the nexus.

<!-- example: bundle/reference/nexus_traverse/collect_5.cpp -->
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
  const auto data = base.meta({{"customers", customers_meta}, {"orders", orders_meta}, {"cities", cities_meta}}).add_relationships({orders_customers, customers_cities});
  try {
    std::cout << data.from("orders").via("items").collect() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "collect: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
collect: NexusTraverse::via: unknown table 'items'
```
<!-- /example -->

## See Also

- [`via`](via.md): add a step
- [`pick`](pick.md): choose features

<div class="pluss-inline-prev-next">
  <a class="next-link" href="drop.html">
    <span class="label">Next</span>
    <span class="title">drop</span>
  </a>
</div>

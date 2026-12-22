<!-- pluss-hand-authored -->

# NexusQuery::prepare

[Back to NexusQuery API Reference](../../nexus_query_api_reference)

## Signature

```cpp
pluss::bundle::NexusQueryPrepared pluss::bundle::NexusQuery::prepare(std::string_view statement) const
```

## What It Does

Keeps a statement as a template so it can be run again and again with different values. Values go in at `{name}` and column or table names at `{@name}`; [`execute`](prepared-execute.md) fills them in.

## Parameters

| Parameter | Meaning |
|---|---|
| `statement` | The SQL statement with its placeholders. |

## Returns

A `NexusQueryPrepared`.

## Errors

A call does not raise; a statement that is not valid is reported when it is run.

## Practical Examples

### Example 1

A statement with a value to fill in.

<!-- example: bundle/reference/nexus_query/prepare_1.cpp -->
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
  const auto prepared = data.query().prepare("select name from customers where customer_id = {id} order by name");
  std::cout << prepared.execute({{"id", std::int64_t{2}}}) << "\n";
  return 0;
}
```

Output

```text
===========
     | name
-----------
0    | Ben 
-----------
[1 cs x 1 feat]
```
<!-- /example -->

### Example 2

A statement with a name to fill in.

<!-- example: bundle/reference/nexus_query/prepare_2.cpp -->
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
  const auto prepared = data.query().prepare("select {@column} from customers order by {@column}");
  std::cout << prepared.execute({}, {{"column", "city"}}) << "\n";
  return 0;
}
```

Output

```text
=============
     | city  
-------------
0    | Accra 
1    | Kumasi
2    | Tema  
-------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 3

A statement with no placeholders.

<!-- example: bundle/reference/nexus_query/prepare_3.cpp -->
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
  const auto prepared = data.query().prepare("select count(*) as n from orders");
  std::cout << prepared.execute() << "\n";
  return 0;
}
```

Output

```text
===========
     | n   
-----------
0    | 4   
-----------
[1 cs x 1 feat]
```
<!-- /example -->

### Example 4

An error: a statement that is not valid is found when it is run.

<!-- example: bundle/reference/nexus_query/prepare_4.cpp -->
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
  const auto prepared = data.query().prepare("select from");
  try {
    std::cout << prepared.execute() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "prepare: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
prepare: NexusQueryPrepared::execute: the statement could not be prepared: near "from": syntax error
```
<!-- /example -->

## See Also

- [`execute`](execute.md): run a statement at once

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="execute.html">
    <span class="label">Previous</span>
    <span class="title">execute</span>
  </a>
  <a class="next-link" href="prepared-execute.html">
    <span class="label">Next</span>
    <span class="title">prepared-execute</span>
  </a>
</div>

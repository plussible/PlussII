<!-- pluss-hand-authored -->

# Nexus::materialize

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
pluss::table::DataFrame pluss::bundle::Nexus::materialize(const pluss::bundle::nexus::JoinPlan& plan) const
```

## What It Does

Runs a join plan and returns the joined table. The steps are run in order, each joining the next table onto the result so far.

## Parameters

| Parameter | Meaning |
|---|---|
| `plan` | The `JoinPlan` to run. |

## Returns

A `DataFrame`: the root table with the features of every table in the plan.

## Errors

Raises `pluss::Error` when a table of the plan is not in the nexus, when a join of the plan is refused, and when the nexus was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The orders with their customers and regions.

<!-- example: bundle/reference/nexus/materialize_1.cpp -->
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
  const auto plan = data.plan("orders", "cities");
  std::cout << data.materialize(plan).features({"order_id", "name", "city", "region"}) << "\n";
  return 0;
}
```

Output

```text
===========================================
     | order_id  name  city   region       
-------------------------------------------
0    | 10        Ada   Accra  Greater Accra
1    | 11        Ada   Accra  Greater Accra
2    | 12        Ben   Tema   Greater Accra
3    | 13        Ben   Tema   Greater Accra
-------------------------------------------
[4 cs x 4 feat]
```
<!-- /example -->

### Example 2

A plan made of inner joins drops orders with no customer.

<!-- example: bundle/reference/nexus/materialize_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto base = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 9.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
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
  const auto plan = data.plan("orders", "customers", pluss::bundle::nexus::JoinHow::Inner);
  std::cout << data.materialize(plan).ncases() << "\n";
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 3

A plan made of left joins keeps them.

<!-- example: bundle/reference/nexus/materialize_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto base = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 9.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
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
  const auto plan = data.plan("orders", "customers");
  std::cout << data.materialize(plan).ncases() << "\n";
  return 0;
}
```

Output

```text
4
```
<!-- /example -->

### Example 4

The number of features grows with each step.

<!-- example: bundle/reference/nexus/materialize_4.cpp -->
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
  const auto plan = data.plan("orders", "cities");
  std::cout << data.materialize(plan).nfeatures() << "\n";
  return 0;
}
```

Output

```text
6
```
<!-- /example -->

### Example 5

An error: the plan names a table the nexus does not have.

<!-- example: bundle/reference/nexus/materialize_5.cpp -->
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
  auto plan = data.plan("orders", "cities");
  plan.root_table = "items";
  try {
    std::cout << data.materialize(plan) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "materialize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
materialize: Nexus::materialize: unknown table 'items'
```
<!-- /example -->

### Example 6

An error: a nexus without a value cannot be used.

<!-- example: bundle/reference/nexus/materialize_6.cpp -->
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
  const pluss::bundle::nexus::JoinPlan plan;
  try {
    std::cout << data.materialize(plan) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "materialize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
materialize: Nexus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`plan`](plan.md): build a plan
- [`run`](run.md): run a stored plan by name
- [`join`](join.md): one join

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="map_frames.html">
    <span class="label">Previous</span>
    <span class="title">map_frames</span>
  </a>
  <a class="next-link" href="meta.html">
    <span class="label">Next</span>
    <span class="title">meta</span>
  </a>
</div>

<!-- pluss-hand-authored -->

# Nexus::reach

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
pluss::Series pluss::bundle::Nexus::reach(std::string_view from, std::string_view to, const pluss::Series& keep) const
```

## What It Does

Carries a choice made on one table across the declared relationships. `keep` marks rows of the table `to` (a non-zero value keeps the row), and the result says, for each row of the table `from`, whether that row leads to a kept row of `to`. A row with no match in `to` is not reached. This is how a selection made on one table, such as a slicer on a dimension, narrows another table that links to it, along one link or several.

Use `reach` to filter one table by a choice made on another. Use `join` or `pull` when the columns of the other table are wanted, not only the answer.

## Parameters

| Parameter | Meaning |
|---|---|
| `from` | The table whose rows are asked about. The result has one entry for each of its rows. |
| `to` | The table the choice was made on. |
| `keep` | One entry for each row of `to`; a non-zero entry keeps that row. |

## Returns

A boolean Series with one entry for each row of `from`: true where the row reaches a kept row of `to`. When `from` and `to` are the same table the result is the selection itself.

## Errors

Raises `pluss::Error` when a table is not in the nexus, when `keep` does not have one entry for each row of `to`, and when no relationship path joins the two tables. Each message begins with `Nexus::reach`.

## Practical Examples

### Example 1

Orders narrowed by a choice of customers: keep the customers of Accra and Tema, and the orders say whether they belong to one of them.

<!-- example: bundle/reference/nexus/reach_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto base = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 3.0}))}})},
  });
  pluss::bundle::nexus::TableMeta customers_meta;
  customers_meta.primary_key = {"customer_id"};
  pluss::bundle::nexus::TableMeta orders_meta;
  orders_meta.primary_key = {"order_id"};
  pluss::bundle::nexus::Relationship orders_customers;
  orders_customers.name = "orders_customers";
  orders_customers.left_table = "orders";
  orders_customers.right_table = "customers";
  orders_customers.keys = {{"customer_id", "customer_id"}};
  orders_customers.cardinality = pluss::bundle::nexus::RelationshipCardinality::ManyToOne;
  const auto data = base.meta({{"customers", customers_meta}, {"orders", orders_meta}}).add_relationships({orders_customers});
  // Keep the customers who live in Accra or Tema; the result says which orders belong to one of them.
  const auto keep = pluss::make_series({1.0, 1.0, 0.0});
  const auto reached = data.reach("orders", "customers", keep);
  const auto orders = data.frame("orders");
  std::cout << DataFrame({{"order_id", orders.features("order_id")}, {"reached", Shelf(reached.to(pluss::ScalarType::Float64))}}).to_string() << "\n";
  return 0;
}
```

Output

```text
========================
     | order_id  reached
------------------------
0    | 10        1      
1    | 11        1      
2    | 12        1      
3    | 13        0      
------------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 2

Two links away. The choice is made on the cities, and both the orders and the customers are asked whether they reach the kept city.

<!-- example: bundle/reference/nexus/reach_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto base = Nexus({
      {"cities", DataFrame({{"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Shelf(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}})},
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 3.0}))}})},
  });
  pluss::bundle::nexus::TableMeta cities_meta;
  cities_meta.primary_key = {"city"};
  pluss::bundle::nexus::TableMeta customers_meta;
  customers_meta.primary_key = {"customer_id"};
  pluss::bundle::nexus::TableMeta orders_meta;
  orders_meta.primary_key = {"order_id"};
  pluss::bundle::nexus::Relationship orders_customers;
  orders_customers.name = "orders_customers";
  orders_customers.left_table = "orders";
  orders_customers.right_table = "customers";
  orders_customers.keys = {{"customer_id", "customer_id"}};
  orders_customers.cardinality = pluss::bundle::nexus::RelationshipCardinality::ManyToOne;
  pluss::bundle::nexus::Relationship customers_cities;
  customers_cities.name = "customers_cities";
  customers_cities.left_table = "customers";
  customers_cities.right_table = "cities";
  customers_cities.keys = {{"city", "city"}};
  customers_cities.cardinality = pluss::bundle::nexus::RelationshipCardinality::ManyToOne;
  const auto data = base.meta({{"cities", cities_meta}, {"customers", customers_meta}, {"orders", orders_meta}}).add_relationships({orders_customers, customers_cities});
  // Keep the Ashanti city only. The orders reach it through the customers, two links away.
  const auto keep = pluss::make_series({0.0, 0.0, 1.0});
  const auto orders = data.frame("orders");
  const auto customers = data.frame("customers");
  std::cout << DataFrame({{"order_id", orders.features("order_id")}, {"reached", Shelf(data.reach("orders", "cities", keep).to(pluss::ScalarType::Float64))}}).to_string() << "\n";
  std::cout << DataFrame({{"customer_id", customers.features("customer_id")}, {"reached", Shelf(data.reach("customers", "cities", keep).to(pluss::ScalarType::Float64))}}).to_string() << "\n";
  return 0;
}
```

Output

```text
========================
     | order_id  reached
------------------------
0    | 10        0      
1    | 11        0      
2    | 12        0      
3    | 13        1      
------------------------
[4 cs x 2 feat]
===========================
     | customer_id  reached
---------------------------
0    | 1            0      
1    | 2            0      
2    | 3            1      
---------------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

A selection of the wrong length is refused.

<!-- example: bundle/reference/nexus/reach_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  try {
    const auto data = Nexus({
        {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}})},
        {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 2.0}))}})},
    });
    const auto keep = pluss::make_series({1.0, 0.0});   // two entries for a table of three rows
    data.reach("orders", "customers", keep);
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
Nexus::reach: the selection has 2 entries but table 'customers' has 3 rows
```
<!-- /example -->

### Example 4

An unknown table is refused.

<!-- example: bundle/reference/nexus/reach_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}})},
      {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 2.0}))}})},
  });
  const auto keep = pluss::make_series({1.0, 0.0, 1.0});
  try {
    data.reach("orders", "suppliers", keep);   // there is no table called suppliers
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
Nexus::reach: unknown table 'suppliers'
```
<!-- /example -->

### Example 5

Two tables with no relationship between them are refused.

<!-- example: bundle/reference/nexus/reach_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  // Two tables that exist, with no relationship declared between them: nothing links the rows of one to the other.
  const auto data = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}})},
      {"warehouses", DataFrame({{"warehouse_id", Shelf(pluss::make_series({7.0, 8.0}))}})},
  });
  try {
    data.reach("customers", "warehouses", pluss::make_series({1.0, 0.0}));
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
Nexus::reach: no relationship path from 'customers' to 'warehouses'
```
<!-- /example -->

## See Also

- [`Nexus::join`](join.md): bring the columns of the other table across the same relationships.
- [`Nexus::add_relationship`](add_relationship.md): declare the link `reach` follows.
- [`Nexus::path`](path.md): the chain of relationships between two tables.

<!-- pluss-hand-authored -->

# Nexus::map_frames

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
pluss::bundle::Nexus pluss::bundle::Nexus::map_frames(const std::function<pluss::table::DataFrame(const pluss::table::DataFrame&)>& fn) const
```

## What It Does

Maps every table through a function and returns a nexus with the same names, relationships and metadata. When a relationship is `enforced` and the new tables break it, the call is refused. [`apply_all`](apply_all.md) is the same call under another name.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | A function from a table to its replacement. |

## Returns

A `Nexus` with every table replaced.

## Errors

Raises `pluss::Error` when the function is empty or returns an undefined table, when an enforced relationship would no longer hold, and when the nexus was declared without a value.

## Practical Examples

### Example 1

Keep the first two cases of every table.

<!-- example: bundle/reference/nexus/map_frames_1.cpp -->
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
  std::cout << data.map_frames([](const DataFrame& table) { return table.head(2); }).frame("orders") << "\n";
  std::cout << data.map_frames([](const DataFrame& table) { return table.head(2); }).frame("customers") << "\n";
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
-----------------------------------
[2 cs x 3 feat]
===============================
     | customer_id  name  city 
-------------------------------
0    | 1            Ada   Accra
1    | 2            Ben   Tema 
-------------------------------
[2 cs x 3 feat]
```
<!-- /example -->

### Example 2

The names are kept.

<!-- example: bundle/reference/nexus/map_frames_2.cpp -->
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
  {
    const auto kept = data.map_frames([](const DataFrame& table) { return table.head(2); });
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

### Example 3

Relationships and metadata are kept.

<!-- example: bundle/reference/nexus/map_frames_3.cpp -->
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
  std::cout << data.map_frames([](const DataFrame& table) { return table.head(2); }).nrelationships() << "\n";
  std::cout << data.map_frames([](const DataFrame& table) { return table.head(2); }).has_meta("orders") << "\n";
  return 0;
}
```

Output

```text
2
1
```
<!-- /example -->

### Example 4

The original is untouched.

<!-- example: bundle/reference/nexus/map_frames_4.cpp -->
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
  const auto shorter = data.map_frames([](const DataFrame& table) { return table.head(2); });
  std::cout << data.frame("orders").ncases() << "\n";
  std::cout << shorter.frame("orders").ncases() << "\n";
  return 0;
}
```

Output

```text
4
2
```
<!-- /example -->

### Example 5

An error: an empty function.

<!-- example: bundle/reference/nexus/map_frames_5.cpp -->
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
  try {
    std::cout << data.map_frames(std::function<DataFrame(const DataFrame&)>{}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "map_frames: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
map_frames: Nexus::map_frames: callback is empty. Pass a function here, such as a lambda: [](const auto& x) { return ...; }.
```
<!-- /example -->

### Example 6

An error: the function returns an undefined table.

<!-- example: bundle/reference/nexus/map_frames_6.cpp -->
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
  try {
    std::cout << data.map_frames([](const DataFrame&) { return DataFrame(); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "map_frames: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
map_frames: Nexus::map_frames: callback returned undefined DataFrame
```
<!-- /example -->

### Example 7

An error: a nexus without a value cannot be used.

<!-- example: bundle/reference/nexus/map_frames_7.cpp -->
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
    std::cout << data.map_frames([](const DataFrame& table) { return table.head(2); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "map_frames: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
map_frames: Nexus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`apply_all`](apply_all.md): the same call
- [`apply`](apply.md): change one table
- [`flow`](flow.md): a step that takes the whole nexus

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="load.html">
    <span class="label">Previous</span>
    <span class="title">load</span>
  </a>
  <a class="next-link" href="materialize.html">
    <span class="label">Next</span>
    <span class="title">materialize</span>
  </a>
</div>

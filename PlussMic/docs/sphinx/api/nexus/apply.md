<!-- pluss-hand-authored -->

# Nexus::apply, Nexus::apply_

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
pluss::bundle::Nexus pluss::bundle::Nexus::apply(std::string_view key, const std::function<pluss::table::DataFrame(const pluss::table::DataFrame&)>& fn) const
pluss::bundle::Nexus& pluss::bundle::Nexus::apply_(std::string_view key, const std::function<pluss::table::DataFrame(const pluss::table::DataFrame&)>& fn)
```

## What It Does

Replaces one table by the result of a function that receives it. `apply` returns a new nexus and leaves this one as it was; `apply_` changes this nexus in place and returns it. When the table is part of a relationship that is `enforced`, the change is refused unless every enforced relationship still holds.

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The table to replace. |
| `fn` | A function from the table to its replacement. |

## Returns

A `Nexus` with that table replaced (`apply`), or a reference to this nexus (`apply_`).

## Errors

Raises `pluss::Error` when the table is not in the nexus, when the function is empty or returns an undefined table, when an enforced relationship would no longer hold, and when the nexus was declared without a value.

## Practical Examples

### Example 1

Keep the first two cases of one table.

<!-- example: bundle/reference/nexus/apply_1.cpp -->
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
  std::cout << data.apply("orders", [](const DataFrame& table) { return table.head(2); }).frame("orders") << "\n";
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
```
<!-- /example -->

### Example 2

The other tables are untouched.

<!-- example: bundle/reference/nexus/apply_2.cpp -->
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
  std::cout << data.apply("orders", [](const DataFrame& table) { return table.head(2); }).frame("customers").ncases() << "\n";
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 3

The original is untouched by `apply`.

<!-- example: bundle/reference/nexus/apply_3.cpp -->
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
  const auto shorter = data.apply("orders", [](const DataFrame& table) { return table.head(2); });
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

### Example 4

In place with `apply_`.

<!-- example: bundle/reference/nexus/apply_4.cpp -->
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
  data.apply_("orders", [](const DataFrame& table) { return table.head(2); });
  std::cout << data.frame("orders").ncases() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 5

The function may return a table of another shape.

<!-- example: bundle/reference/nexus/apply_5.cpp -->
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
  std::cout << data.apply("orders", [](const DataFrame& table) { return table.features({"total"}); }).frame("orders") << "\n";
  return 0;
}
```

Output

```text
============
     | total
------------
0    | 25   
1    | 40   
2    | 15   
3    | 30   
------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 6

An enforced relationship refuses a change that would break it.

<!-- example: bundle/reference/nexus/apply_6.cpp -->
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
  orders_customers.enforced = true;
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
    std::cout << data.apply("customers", [](const DataFrame& table) { return table.head(1); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "apply: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
apply: Nexus::apply: enforced relationship 'orders_customers' would be violated
```
<!-- /example -->

### Example 7

An error: a table that is not there.

<!-- example: bundle/reference/nexus/apply_7.cpp -->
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
    std::cout << data.apply("items", [](const DataFrame& table) { return table.head(2); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "apply: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
apply: Nexus::apply: unknown key 'items'
```
<!-- /example -->

### Example 8

An error: an empty function.

<!-- example: bundle/reference/nexus/apply_8.cpp -->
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
    std::cout << data.apply("orders", std::function<DataFrame(const DataFrame&)>{}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "apply: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
apply: Nexus::apply: callback is empty. Pass a function here, such as a lambda: [](const auto& x) { return ...; }.
```
<!-- /example -->

### Example 9

An error: the function returns an undefined table.

<!-- example: bundle/reference/nexus/apply_9.cpp -->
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
    std::cout << data.apply("orders", [](const DataFrame&) { return DataFrame(); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "apply: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
apply: Nexus::apply: callback returned undefined DataFrame
```
<!-- /example -->

### Example 10

An error: a nexus without a value cannot be used.

<!-- example: bundle/reference/nexus/apply_10.cpp -->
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
    std::cout << data.apply("orders", [](const DataFrame& table) { return table.head(2); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "apply: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
apply: Nexus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`apply_all`](apply_all.md): the same function on every table
- [`inject`](inject.md): add a new table
- [`add_relationship`](add_relationship.md): declare a link

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="add_relationship.html">
    <span class="label">Previous</span>
    <span class="title">add_relationship</span>
  </a>
  <a class="next-link" href="apply_all.html">
    <span class="label">Next</span>
    <span class="title">apply_all</span>
  </a>
</div>

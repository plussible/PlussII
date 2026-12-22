<!-- pluss-hand-authored -->

# Locus::link, Locus::link_

[Back to Locus API Reference](../../locus_api_reference)

## Signature

```cpp
pluss::bundle::Locus pluss::bundle::Locus::link(const pluss::bundle::locus::Relationship& rel) const
pluss::bundle::Locus pluss::bundle::Locus::link(std::string_view left, std::string_view right, std::string_view key, pluss::bundle::locus::RelationshipCardinality cardinality = pluss::bundle::locus::RelationshipCardinality::ManyToOne) const
pluss::bundle::Locus pluss::bundle::Locus::link(std::string_view left, std::string_view left_key, std::string_view right, std::string_view right_key, pluss::bundle::locus::RelationshipCardinality cardinality = pluss::bundle::locus::RelationshipCardinality::ManyToOne) const
pluss::bundle::Locus& pluss::bundle::Locus::link_(const pluss::bundle::locus::Relationship& rel)
```

## What It Does

Declares a link between two tables. The first form takes a `Relationship`; the second names the two tables and the one stream they share; the third names the two tables with a stream for each side. The cardinality defaults to `ManyToOne`, as for an order that belongs to one customer. An empty name is filled in as `left->right`. Both tables and their key streams must exist. `link` returns a new workspace and leaves this one as it was; `link_` changes this workspace in place and returns it.

## Parameters

| Parameter | Meaning |
|---|---|
| `rel` | The `Relationship` to declare; see [`add_relationship`](add_relationship.md). |
| `left, right` | The tables, the one that holds the references first. |
| `key` | The stream both tables share. |
| `left_key, right_key` | The stream of each side. |
| `cardinality` | `OneToOne`, `OneToMany`, `ManyToOne` or `ManyToMany`; default `ManyToOne`. |

## Returns

A `Locus` with the link added (`link`), or a reference to this workspace (`link_`).

## Errors

Raises `pluss::Error` when a table is not in the workspace, when a key stream is not in its table, when the name is already declared, and when the workspace was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A link from a `Relationship`.

<!-- example: bundle/reference/locus/link_1.cpp -->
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
  const auto linked = data.link(orders_customers);
  for (const auto& rel : linked.relationships()) std::cout << rel.name << ": " << rel.left_table << " -> " << rel.right_table << "\n";
  return 0;
}
```

Output

```text
orders_customers: orders -> customers
```
<!-- /example -->

### Example 2

Two tables that share a stream of the same name.

<!-- example: bundle/reference/locus/link_2.cpp -->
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
      {"cities", Catalog({{"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Stream(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}})},
  });
  const auto linked = data.link("orders", "customers", "customer_id");
  for (const auto& rel : linked.relationships()) std::cout << rel.name << ": " << rel.left_table << " -> " << rel.right_table << "\n";
  std::cout << (linked.relationships().front().cardinality == locus::RelationshipCardinality::ManyToOne) << "\n";
  return 0;
}
```

Output

```text
orders->customers: orders -> customers
1
```
<!-- /example -->

### Example 3

A stream for each side, and a cardinality.

<!-- example: bundle/reference/locus/link_3.cpp -->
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
  const auto linked = data.link("customers", "customer_id", "orders", "customer_id", locus::RelationshipCardinality::OneToMany);
  for (const auto& rel : linked.relationships()) std::cout << rel.name << ": " << rel.left_table << " -> " << rel.right_table << "\n";
  std::cout << (linked.relationships().front().cardinality == locus::RelationshipCardinality::OneToMany) << "\n";
  return 0;
}
```

Output

```text
customers->orders: customers -> orders
1
```
<!-- /example -->

### Example 4

The default name is `left->right`.

<!-- example: bundle/reference/locus/link_4.cpp -->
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
  const auto linked = data.link("orders", "customers", "customer_id");
  std::cout << linked.relationships().front().name << "\n";
  std::cout << std::boolalpha << (linked.has_relationship("orders->customers")) << "\n";
  return 0;
}
```

Output

```text
orders->customers
true
```
<!-- /example -->

### Example 5

The original is untouched by `link`.

<!-- example: bundle/reference/locus/link_5.cpp -->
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
  const auto linked = data.link("orders", "customers", "customer_id");
  std::cout << data.nrelationships() << "\n";
  std::cout << linked.nrelationships() << "\n";
  return 0;
}
```

Output

```text
0
1
```
<!-- /example -->

### Example 6

In place with `link_`.

<!-- example: bundle/reference/locus/link_6.cpp -->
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
  data.link_(orders_customers);
  std::cout << data.nrelationships() << "\n";
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 7

An error: a table that is not in the workspace.

<!-- example: bundle/reference/locus/link_7.cpp -->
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
    std::cout << data.link("orders", "items", "customer_id").nrelationships() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "link: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
link: Locus::link: unknown catalog 'items'
```
<!-- /example -->

### Example 8

An error: a key stream that is not in its table.

<!-- example: bundle/reference/locus/link_8.cpp -->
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
    std::cout << data.link("orders", "buyer", "customers", "customer_id").nrelationships() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "link: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
link: Locus::link: catalog 'orders' has no key 'buyer'
```
<!-- /example -->

### Example 9

An error: the same name twice.

<!-- example: bundle/reference/locus/link_9.cpp -->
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
  const auto linked = data.link(orders_customers);
  try {
    std::cout << linked.link(orders_customers).nrelationships() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "link: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
link: Locus::link: duplicate relationship name 'orders_customers'
```
<!-- /example -->

### Example 10

An error: a workspace without a value cannot be used.

<!-- example: bundle/reference/locus/link_10.cpp -->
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
    std::cout << data.link("orders", "customers", "customer_id").nrelationships() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "link: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
link: Locus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`add_relationship`](add_relationship.md): the same declaration with a `Relationship`
- [`unlink`](unlink.md): remove a link
- [`relationships`](relationships.md): list the links

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="keys.html">
    <span class="label">Previous</span>
    <span class="title">keys</span>
  </a>
  <a class="next-link" href="links.html">
    <span class="label">Next</span>
    <span class="title">links</span>
  </a>
</div>

<!-- pluss-hand-authored -->

# Locus::apply_all

[Back to Locus API Reference](../../locus_api_reference)

## Signature

```cpp
pluss::bundle::Locus pluss::bundle::Locus::apply_all(const CatalogFn& fn) const
```

## What It Does

Replaces every table by the result of a function that receives it, keeping the table names, the links and the metadata.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | A function from a table to its replacement. |

## Returns

A `Locus` with every table replaced.

## Errors

Raises `pluss::Error` when the function is empty or returns an undefined table, and when the workspace was declared without a value.

## Practical Examples

### Example 1

Keep the first two records of every table.

<!-- example: bundle/reference/locus/apply_all_1.cpp -->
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
  std::cout << data.apply_all([](const Catalog& table) { return table.head(2); }).catalog("orders") << "\n";
  std::cout << data.apply_all([](const Catalog& table) { return table.head(2); }).catalog("customers") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [order_id, customer_id, total]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
order_id                 | Series       | Series[float64]  | 2       | [10, 11]                                         
customer_id              | Series       | Series[float64]  | 2       | [1, 1]                                           
total                    | Series       | Series[float64]  | 2       | [25, 40]                                         
========================================================================================================================

========================================================================================================================
kindle::Catalog  keys=3
keys: [customer_id, name, city]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
customer_id              | Series       | Series[float64]  | 2       | [1, 2]                                           
name                     | Note         | Note             | 2       | [Ada, Ben]                                       
city                     | Note         | Note             | 2       | [Accra, Tema]                                    
========================================================================================================================
```
<!-- /example -->

### Example 2

The names are kept.

<!-- example: bundle/reference/locus/apply_all_2.cpp -->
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
    const auto kept = data.apply_all([](const Catalog& table) { return table.head(2); });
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

Links and metadata are kept.

<!-- example: bundle/reference/locus/apply_all_3.cpp -->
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
  std::cout << data.apply_all([](const Catalog& table) { return table.head(2); }).nrelationships() << "\n";
  std::cout << data.apply_all([](const Catalog& table) { return table.head(2); }).has_meta("orders") << "\n";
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

<!-- example: bundle/reference/locus/apply_all_4.cpp -->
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
  const auto shorter = data.apply_all([](const Catalog& table) { return table.head(2); });
  std::cout << data.catalog("orders").maxentries() << "\n";
  std::cout << shorter.catalog("orders").maxentries() << "\n";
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

<!-- example: bundle/reference/locus/apply_all_5.cpp -->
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
    std::cout << data.apply_all(std::function<Catalog(const Catalog&)>{}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "apply_all: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
apply_all: Locus::apply_all: callback is empty. Pass a function here, such as a lambda: [](const auto& x) { return ...; }.
```
<!-- /example -->

### Example 6

An error: the function returns an undefined table.

<!-- example: bundle/reference/locus/apply_all_6.cpp -->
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
    std::cout << data.apply_all([](const Catalog&) { return Catalog(); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "apply_all: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
apply_all: Locus::apply_all: callback returned an undefined Catalog
```
<!-- /example -->

### Example 7

An error: a workspace without a value cannot be used.

<!-- example: bundle/reference/locus/apply_all_7.cpp -->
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
    std::cout << data.apply_all([](const Catalog& table) { return table.head(2); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "apply_all: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
apply_all: Locus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`apply`](apply.md): change one table
- [`flow`](flow.md): a step that takes the whole workspace

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="apply.html">
    <span class="label">Previous</span>
    <span class="title">apply</span>
  </a>
  <a class="next-link" href="audit.html">
    <span class="label">Next</span>
    <span class="title">audit</span>
  </a>
</div>

<!-- pluss-hand-authored -->

# Locus::deduce

[Back to Locus API Reference](../../locus_api_reference)

## Signature

```cpp
pluss::table::DataFrame pluss::bundle::Locus::deduce(double min_confidence = 0.5) const
```

## What It Does

Looks for relationships that are not declared. It compares the feature names of the tables, keeps the pairs where one side is unique, and gives each proposal a confidence. Nothing is added to the workspace: declare the ones you accept with [`add_relationship`](add_relationship.md). The tables are read as aligned tables: a ragged catalog is padded under the workspace policy first (see [`policy`](policy.md)).

## Parameters

| Parameter | Meaning |
|---|---|
| `min_confidence` | The lowest confidence to report, from 0 to 1. Raising it keeps only the surest proposals. |

## Returns

A `DataFrame` with one case for each proposal and the features `name`, `left`, `right`, `left_key`, `right_key`, `cardinality`, `left_unique`, `right_unique`, `left_declared`, `right_declared`, `confidence` and `basis`.

## Errors

Raises `pluss::Error` when `min_confidence` is outside 0 to 1, and when the workspace was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Proposals for the three tables.

<!-- example: bundle/reference/locus/deduce_1.cpp -->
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
      {"cities", Catalog({{"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Stream(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}})},
  });
  std::cout << data.deduce().features({"left", "right", "left_key", "cardinality", "confidence"}) << "\n";
  return 0;
}
```

Output

```text
==============================================================
     | left       right   left_key     cardinality  confidence
--------------------------------------------------------------
0    | customers  orders  customer_id  one_to_many  0.55      
1    | customers  cities  city         one_to_one   0.75      
--------------------------------------------------------------
[2 cs x 5 feat]
```
<!-- /example -->

### Example 2

The basis of each proposal.

<!-- example: bundle/reference/locus/deduce_2.cpp -->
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
      {"cities", Catalog({{"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Stream(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}})},
  });
  std::cout << data.deduce().features({"name", "basis"}) << "\n";
  return 0;
}
```

Output

```text
=====================================================
     | name                    basis                 
-----------------------------------------------------
0    | customers_orders_cust~  shared_name+left_uniq~
1    | customers_cities_city   shared_name+left_uniq~
-----------------------------------------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 3

A higher bar leaves fewer proposals.

<!-- example: bundle/reference/locus/deduce_3.cpp -->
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
      {"cities", Catalog({{"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Stream(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}})},
  });
  std::cout << data.deduce(0.99).ncases() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 4

A bar between the two confidences keeps only the surer proposal.

<!-- example: bundle/reference/locus/deduce_4.cpp -->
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
      {"cities", Catalog({{"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Stream(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}})},
  });
  std::cout << data.deduce(0.7).ncases() << "\n";
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 5

With the metadata declared the keys are known.

<!-- example: bundle/reference/locus/deduce_5.cpp -->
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
  std::cout << data.deduce().features({"left", "right", "left_declared", "right_declared", "confidence"}) << "\n";
  return 0;
}
```

Output

```text
===================================================================
     | left       right   left_declared  right_declared  confidence
-------------------------------------------------------------------
0    | customers  orders  true           false           0.675     
1    | customers  cities  false          true            0.875     
-------------------------------------------------------------------
[2 cs x 5 feat]
```
<!-- /example -->

### Example 6

Two tables with nothing in common give no proposals.

<!-- example: bundle/reference/locus/deduce_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"a", Catalog({{"x", Stream(pluss::make_series({1.0, 2.0}))}})},
      {"b", Catalog({{"y", Stream(pluss::make_series({1.0, 2.0}))}})},
  });
  std::cout << data.deduce().ncases() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 7

An error: the bar is outside 0 to 1.

<!-- example: bundle/reference/locus/deduce_7.cpp -->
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
      {"cities", Catalog({{"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Stream(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}})},
  });
  try {
    std::cout << data.deduce(1.5) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "deduce: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
deduce: Locus::deduce: min_confidence must be in [0, 1]
```
<!-- /example -->

### Example 8

An error: a workspace without a value cannot be used.

<!-- example: bundle/reference/locus/deduce_8.cpp -->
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
    std::cout << data.deduce() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "deduce: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
deduce: Locus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`add_relationship`](add_relationship.md): declare one
- [`scan`](scan.md): check what is declared

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="check.html">
    <span class="label">Previous</span>
    <span class="title">check</span>
  </a>
  <a class="next-link" href="default_policy.html">
    <span class="label">Next</span>
    <span class="title">default_policy</span>
  </a>
</div>

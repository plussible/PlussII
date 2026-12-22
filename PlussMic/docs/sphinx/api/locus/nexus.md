<!-- pluss-hand-authored -->

# Locus::nexus

[Back to Locus API Reference](../../locus_api_reference)

## Signature

```cpp
pluss::bundle::Nexus pluss::bundle::Locus::nexus(const Policy& policy = std::nullopt) const
```

## What It Does

Gives the workspace as a `Nexus`: every catalog aligned into a rectangular `DataFrame` under the workspace [`policy`](policy.md), with the links, the metadata and the saved plans carried over. It is the explicit bridge to the table side, for the reports, the SQL and anything that needs rectangular data. The result is kept until the workspace changes, so asking again costs nothing; a policy given here is used for this call only.

## Parameters

| Parameter | Meaning |
|---|---|
| `policy` | A `TabelizePolicy` for this call; the workspace policy when left out. See [`policy`](policy.md) for its fields. |

## Returns

A `Nexus` with the same table names.

## Errors

Raises `pluss::Error` when the policy refuses a catalog (for example `Strict` with catalogs whose streams differ in length), and when the workspace was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A two-table workspace as a `Nexus`.

<!-- example: bundle/reference/locus/nexus_1.cpp -->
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
  const auto aligned = data.nexus();
  std::cout << aligned.ntables() << "\n";
  std::cout << aligned.frame("orders").ncases() << "\n";
  return 0;
}
```

Output

```text
2
4
```
<!-- /example -->

### Example 2

A ragged catalog is padded to the longest stream.

<!-- example: bundle/reference/locus/nexus_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"left", Catalog({{"a", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"b", Stream(pluss::make_series({4.0, 5.0}))}})},
      {"right", Catalog({{"c", Stream(pluss::make_series({7.0, 8.0, 9.0, 10.0}))}})},
  });
  const auto aligned = data.nexus();
  std::cout << aligned.frame("left").ncases() << "\n";
  std::cout << aligned.frame("left").features({"b"}) << "\n";
  return 0;
}
```

Output

```text
3
===========
     | b   
-----------
0    | 4   
1    | 5   
2    | NULL
-----------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 3

Links and metadata come along.

<!-- example: bundle/reference/locus/nexus_3.cpp -->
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
  const auto aligned = data.nexus();
  std::cout << aligned.nrelationships() << "\n";
  std::cout << std::boolalpha << (aligned.has_meta("orders")) << "\n";
  return 0;
}
```

Output

```text
2
true
```
<!-- /example -->

### Example 4

A policy for this call only: cut to the shortest stream.

<!-- example: bundle/reference/locus/nexus_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"left", Catalog({{"a", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"b", Stream(pluss::make_series({4.0, 5.0}))}})},
      {"right", Catalog({{"c", Stream(pluss::make_series({7.0, 8.0, 9.0, 10.0}))}})},
  });
  pluss::kindle::TabelizePolicy policy;
  policy.align = pluss::kindle::Align::Inner;
  std::cout << data.nexus(policy).frame("left").ncases() << "\n";
  std::cout << data.nexus().frame("left").ncases() << "\n";
  return 0;
}
```

Output

```text
2
3
```
<!-- /example -->

### Example 5

An error: a strict policy refuses a ragged catalog.

<!-- example: bundle/reference/locus/nexus_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"left", Catalog({{"a", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"b", Stream(pluss::make_series({4.0, 5.0}))}})},
      {"right", Catalog({{"c", Stream(pluss::make_series({7.0, 8.0, 9.0, 10.0}))}})},
  });
  pluss::kindle::TabelizePolicy policy;
  policy.align = pluss::kindle::Align::Strict;
  try {
    std::cout << data.nexus(policy).ntables() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nexus: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nexus: Locus::nexus: the keys differ in length or labels, and padding is opt-in. Pad with nulls by tabelize({.align = Align::Outer}), with a value by adding .fill = FillPolicy::Scalar and .fill_scalar, or pass a RaggedPolicy with absent = Null or Fill
```
<!-- /example -->

### Example 6

An error: a workspace without a value cannot be used.

<!-- example: bundle/reference/locus/nexus_6.cpp -->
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
    std::cout << data.nexus().ntables() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nexus: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nexus: Locus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`policy`](policy.md): how the alignment is done
- [`from_nexus`](from_nexus.md): the way back
- [`query`](query.md): SQL over the aligned tables

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="neighbors.html">
    <span class="label">Previous</span>
    <span class="title">neighbors</span>
  </a>
  <a class="next-link" href="notinf.html">
    <span class="label">Next</span>
    <span class="title">notinf</span>
  </a>
</div>

<!-- pluss-hand-authored -->

# Locus::cache_stats

[Back to Locus API Reference](../../locus_api_reference)

## Signature

```cpp
std::pair<std::int64_t, std::int64_t> pluss::bundle::Locus::cache_stats() const
```

## What It Does

Counts the alignments done for [`nexus`](nexus.md): a pair `(hits, misses)`. A catalog is aligned once for each policy and reused by every workspace derived from this one until that catalog changes. The count is per catalog, not per call: a second `nexus()` on the same workspace is answered from its own cached result and records nothing.

## Parameters

None.

## Returns

A `std::pair<std::int64_t, std::int64_t>`: `first` is the hits, `second` the misses.

## Errors

Raises `pluss::Error` when the workspace was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The first `nexus` aligns every catalog once.

<!-- example: bundle/reference/locus/cache_stats_1.cpp -->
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
  const auto before = data.cache_stats();
  (void)data.nexus();
  const auto after = data.cache_stats();
  std::cout << after.second - before.second << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 2

A second call on the same workspace records nothing.

<!-- example: bundle/reference/locus/cache_stats_2.cpp -->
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
  (void)data.nexus();
  const auto before = data.cache_stats();
  (void)data.nexus();
  const auto after = data.cache_stats();
  std::cout << after.second - before.second << "\n";
  std::cout << after.first - before.first << "\n";
  return 0;
}
```

Output

```text
0
0
```
<!-- /example -->

### Example 3

A derived workspace finds the catalogs it shares as hits.

<!-- example: bundle/reference/locus/cache_stats_3.cpp -->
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
  (void)data.nexus();
  const auto before = data.cache_stats();
  (void)data.unlink("orders_customers").nexus();
  const auto after = data.cache_stats();
  std::cout << after.second - before.second << "\n";
  std::cout << after.first - before.first << "\n";
  return 0;
}
```

Output

```text
0
3
```
<!-- /example -->

### Example 4

A replaced catalog is aligned again.

<!-- example: bundle/reference/locus/cache_stats_4.cpp -->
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
  (void)data.nexus();
  const auto before = data.cache_stats();
  (void)data.with("orders", Catalog({{"order_id", Stream(pluss::make_series({1.0, 2.0}))}})).nexus();
  const auto after = data.cache_stats();
  std::cout << after.second - before.second << "\n";
  std::cout << after.first - before.first << "\n";
  return 0;
}
```

Output

```text
1
1
```
<!-- /example -->

### Example 5

An error: a workspace without a value cannot be used.

<!-- example: bundle/reference/locus/cache_stats_5.cpp -->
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
    std::cout << data.cache_stats().first << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "cache_stats: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
cache_stats: Locus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`nexus`](nexus.md): the call that fills the cache
- [`policy`](policy.md): a new policy is a new cache line

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="audit_report.html">
    <span class="label">Previous</span>
    <span class="title">audit_report</span>
  </a>
  <a class="next-link" href="catalog.html">
    <span class="label">Next</span>
    <span class="title">catalog</span>
  </a>
</div>

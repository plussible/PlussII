<!-- pluss-hand-authored -->

# Locus::with_policy, Locus::with_policy_

[Back to Locus API Reference](../../locus_api_reference)

## Signature

```cpp
pluss::bundle::Locus pluss::bundle::Locus::with_policy(const pluss::kindle::TabelizePolicy& policy) const
pluss::bundle::Locus& pluss::bundle::Locus::with_policy_(const pluss::kindle::TabelizePolicy& policy)
```

## What It Does

Gives the workspace another alignment policy. `with_policy` returns a new workspace and leaves this one as it was; `with_policy_` changes this workspace in place and returns it. Every call that needs one rectangular table reads the policy; see [`policy`](policy.md) for the fields.

## Parameters

| Parameter | Meaning |
|---|---|
| `policy` | The `TabelizePolicy` to use from now on; see [`policy`](policy.md) for the fields. |

## Returns

A `Locus` (`with_policy`), or a reference to this workspace (`with_policy_`).

## Errors

Raises `pluss::Error` when the workspace was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Cut a ragged catalog to its shortest stream.

<!-- example: bundle/reference/locus/with_policy_1.cpp -->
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
  const auto trimmed = data.with_policy(policy);
  std::cout << data.nexus().frame("left").ncases() << "\n";
  std::cout << trimmed.nexus().frame("left").ncases() << "\n";
  return 0;
}
```

Output

```text
3
2
```
<!-- /example -->

### Example 2

The original keeps its policy.

<!-- example: bundle/reference/locus/with_policy_2.cpp -->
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
  const auto trimmed = data.with_policy(policy);
  std::cout << std::boolalpha << (data.policy().align == pluss::kindle::Align::Outer) << "\n";
  std::cout << std::boolalpha << (trimmed.policy().align == pluss::kindle::Align::Inner) << "\n";
  return 0;
}
```

Output

```text
true
true
```
<!-- /example -->

### Example 3

In place with `with_policy_`.

<!-- example: bundle/reference/locus/with_policy_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Locus({
      {"left", Catalog({{"a", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"b", Stream(pluss::make_series({4.0, 5.0}))}})},
      {"right", Catalog({{"c", Stream(pluss::make_series({7.0, 8.0, 9.0, 10.0}))}})},
  });
  pluss::kindle::TabelizePolicy policy;
  policy.align = pluss::kindle::Align::Inner;
  data.with_policy_(policy);
  std::cout << data.nexus().frame("right").ncases() << "\n";
  return 0;
}
```

Output

```text
4
```
<!-- /example -->

### Example 4

Padding with a number instead of nulls.

<!-- example: bundle/reference/locus/with_policy_4.cpp -->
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
  policy.fill = pluss::kindle::FillPolicy::Scalar;
  policy.fill_scalar = pluss::mic::FillValue(0.0);
  std::cout << data.with_policy(policy).nexus().frame("left").features({"b"}) << "\n";
  return 0;
}
```

Output

```text
===========
     | b   
-----------
0    | 4   
1    | 5   
2    | 0   
-----------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 5

Links and metadata are kept.

<!-- example: bundle/reference/locus/with_policy_5.cpp -->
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
  pluss::kindle::TabelizePolicy policy;
  policy.align = pluss::kindle::Align::Inner;
  std::cout << data.with_policy(policy).nrelationships() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 6

An error: a workspace without a value cannot be used.

<!-- example: bundle/reference/locus/with_policy_6.cpp -->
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
    std::cout << data.with_policy(Locus::default_policy()).ntables() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "with_policy: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
with_policy: Locus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`policy`](policy.md): read the policy
- [`nexus`](nexus.md): the aligned workspace the policy builds

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="with.html">
    <span class="label">Previous</span>
    <span class="title">with</span>
  </a>
  <a class="next-link" href="without.html">
    <span class="label">Next</span>
    <span class="title">without</span>
  </a>
</div>

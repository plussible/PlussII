<!-- pluss-hand-authored -->

# Locus::from_nexus

[Back to Locus API Reference](../../locus_api_reference)

## Signature

```cpp
static pluss::bundle::Locus pluss::bundle::Locus::from_nexus(const pluss::bundle::Nexus& nexus)
```

## What It Does

Builds a workspace from a `Nexus`: each `DataFrame` becomes a `Catalog`, and the links, the metadata and the saved plans are carried over. [`nexus`](nexus.md) is the way back.

## Parameters

| Parameter | Meaning |
|---|---|
| `nexus` | The `Nexus` to read. |

## Returns

A `Locus` with the same table names, links, metadata and plans.

## Errors

Raises `pluss::Error` when the `Nexus` was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The tables become catalogs.

<!-- example: bundle/reference/locus/from_nexus_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::bundle::Nexus;
using pluss::table::DataFrame;

int main() {
  const auto source = pluss::bundle::Nexus({
      {"orders", pluss::table::DataFrame({{"order_id", pluss::table::Shelf(pluss::make_series({1.0, 2.0}))}})},
  });
  const auto data = Locus::from_nexus(source);
  std::cout << data.ntables() << "\n";
  std::cout << data.catalog("orders").maxentries() << "\n";
  return 0;
}
```

Output

```text
1
2
```
<!-- /example -->

### Example 2

Links and metadata are carried over.

<!-- example: bundle/reference/locus/from_nexus_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::bundle::Nexus;
using pluss::table::DataFrame;

int main() {
  const auto source = pluss::bundle::Nexus({
      {"customers", pluss::table::DataFrame({{"customer_id", pluss::table::Shelf(pluss::make_series({1.0, 2.0}))}})},
      {"orders", pluss::table::DataFrame({{"order_id", pluss::table::Shelf(pluss::make_series({10.0, 11.0}))}, {"customer_id", pluss::table::Shelf(pluss::make_series({1.0, 2.0}))}})},
  });
  pluss::bundle::nexus::Relationship rel;
  rel.name = "orders_customers";
  rel.left_table = "orders";
  rel.right_table = "customers";
  rel.keys = {{"customer_id", "customer_id"}};
  const auto data = Locus::from_nexus(source.add_relationship(rel));
  std::cout << data.nrelationships() << "\n";
  std::cout << std::boolalpha << (data.has_relationship("orders_customers")) << "\n";
  return 0;
}
```

Output

```text
1
true
```
<!-- /example -->

### Example 3

The way back gives the same shape.

<!-- example: bundle/reference/locus/from_nexus_3.cpp -->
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
  const auto back = Locus::from_nexus(data.nexus());
  std::cout << std::boolalpha << (back.keys() == data.keys()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 4

A `Nexus` with no tables.

<!-- example: bundle/reference/locus/from_nexus_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::bundle::Nexus;
using pluss::table::DataFrame;

int main() {
  const auto source = pluss::bundle::Nexus(std::vector<std::pair<std::string, pluss::table::DataFrame>>{});
  const auto data = Locus::from_nexus(source);
  std::cout << data.ntables() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 5

An error: a `Nexus` without a value.

<!-- example: bundle/reference/locus/from_nexus_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::bundle::Nexus;
using pluss::table::DataFrame;

int main() {
  auto source = pluss::bundle::Nexus({{"orders", pluss::table::DataFrame({{"order_id", pluss::table::Shelf(pluss::make_series({1.0}))}})}});
  const auto taken = std::move(source);
  try {
    std::cout << Locus::from_nexus(source).ntables() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "from_nexus: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
from_nexus: Locus::from_nexus: undefined Nexus
```
<!-- /example -->

## See Also

- [`nexus`](nexus.md): the way back
- [`from_archive`](from_archive.md): start from an archive

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="from_archive.html">
    <span class="label">Previous</span>
    <span class="title">from_archive</span>
  </a>
  <a class="next-link" href="get.html">
    <span class="label">Next</span>
    <span class="title">get</span>
  </a>
</div>

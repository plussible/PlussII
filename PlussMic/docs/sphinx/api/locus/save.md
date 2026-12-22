<!-- pluss-hand-authored -->

# Locus::save

[Back to Locus API Reference](../../locus_api_reference)

## Signature

```cpp
void pluss::bundle::Locus::save(std::string_view directory, const pluss::bundle::locus::StoreOptions& options = {}) const
```

## What It Does

Writes the workspace to a directory so it can be read back: one file for each table under `tables`, named by its position and its name, such as `tables/0_customers.parquet`, and the `manifest`, `schema`, `graph` and `views` files that describe the tables, their metadata, the relationships and the stored plans. [`read`](read.md) restores a workspace from it.

## Parameters

| Parameter | Meaning |
|---|---|
| `directory` | The folder to write; it is created when it is not there. |
| `options` | A `StoreOptions`; see the fields below. |

### StoreOptions

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `kind` | ``StoreKind`` | ``Parquet`` | The format of the table files: `Csv`, `Json` or `Parquet`. |
| `manifest` | ``std::string`` | ``manifest.csv`` | The file that lists the tables. |
| `schema` | ``std::string`` | ``schema.csv`` | The file that describes the tables and their metadata. |
| `graph` | ``std::string`` | ``graph.csv`` | The file that holds the relationships. |
| `views` | ``std::string`` | ``views.csv`` | The file that holds the stored plans. |
| `tables` | ``std::string`` | ``tables`` | The folder, inside the directory, that holds the table files. |

## Returns

Nothing (`void`).

## Errors

Raises `pluss::Error` when the directory cannot be written, and when the workspace was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The default layout: Parquet tables.

<!-- example: bundle/reference/locus/save_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <algorithm>
#include <filesystem>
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
  data.save("workspace");
  std::vector<std::string> found;
  for (const auto& entry : std::filesystem::recursive_directory_iterator("workspace")) if (entry.is_regular_file()) found.push_back(std::filesystem::relative(entry.path(), "workspace").generic_string());
  std::sort(found.begin(), found.end());
  for (const auto& name : found) std::cout << name << "\n";
  return 0;
}
```

Output

```text
graph.csv
manifest.csv
schema.csv
tables/0_customers/stream_000000.parquet
tables/0_customers/stream_000001.parquet
tables/0_customers/stream_000002.parquet
tables/0_customers/streams.csv
tables/1_orders/stream_000000.parquet
tables/1_orders/stream_000001.parquet
tables/1_orders/stream_000002.parquet
tables/1_orders/streams.csv
tables/2_cities/stream_000000.parquet
tables/2_cities/stream_000001.parquet
tables/2_cities/streams.csv
views.csv
```
<!-- /example -->

### Example 2

CSV tables.

<!-- example: bundle/reference/locus/save_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <algorithm>
#include <filesystem>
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
  locus::StoreOptions options;
  options.kind = locus::StoreKind::Csv;
  data.save("workspace", options);
  std::vector<std::string> found;
  for (const auto& entry : std::filesystem::recursive_directory_iterator("workspace")) if (entry.is_regular_file()) found.push_back(std::filesystem::relative(entry.path(), "workspace").generic_string());
  std::sort(found.begin(), found.end());
  for (const auto& name : found) std::cout << name << "\n";
  return 0;
}
```

Output

```text
graph.csv
manifest.csv
schema.csv
tables/0_customers/stream_000000.csv
tables/0_customers/stream_000001.csv
tables/0_customers/stream_000002.csv
tables/0_customers/streams.csv
tables/1_orders/stream_000000.csv
tables/1_orders/stream_000001.csv
tables/1_orders/stream_000002.csv
tables/1_orders/streams.csv
tables/2_cities/stream_000000.csv
tables/2_cities/stream_000001.csv
tables/2_cities/streams.csv
views.csv
```
<!-- /example -->

### Example 3

JSON tables.

<!-- example: bundle/reference/locus/save_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <algorithm>
#include <filesystem>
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
  locus::StoreOptions options;
  options.kind = locus::StoreKind::Json;
  data.save("workspace", options);
  std::vector<std::string> found;
  for (const auto& entry : std::filesystem::recursive_directory_iterator("workspace")) if (entry.is_regular_file()) found.push_back(std::filesystem::relative(entry.path(), "workspace").generic_string());
  std::sort(found.begin(), found.end());
  for (const auto& name : found) std::cout << name << "\n";
  return 0;
}
```

Output

```text
graph.csv
manifest.csv
schema.csv
tables/0_customers/stream_000000.json
tables/0_customers/stream_000001.json
tables/0_customers/stream_000002.json
tables/0_customers/streams.csv
tables/1_orders/stream_000000.json
tables/1_orders/stream_000001.json
tables/1_orders/stream_000002.json
tables/1_orders/streams.csv
tables/2_cities/stream_000000.json
tables/2_cities/stream_000001.json
tables/2_cities/streams.csv
views.csv
```
<!-- /example -->

### Example 4

Other names for the description files and the tables folder.

<!-- example: bundle/reference/locus/save_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <algorithm>
#include <filesystem>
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
  locus::StoreOptions options;
  options.kind = locus::StoreKind::Csv;
  options.manifest = "index.csv";
  options.schema = "types.csv";
  options.graph = "links.csv";
  options.views = "plans.csv";
  options.tables = "data";
  data.save("workspace", options);
  std::vector<std::string> found;
  for (const auto& entry : std::filesystem::recursive_directory_iterator("workspace")) if (entry.is_regular_file()) found.push_back(std::filesystem::relative(entry.path(), "workspace").generic_string());
  std::sort(found.begin(), found.end());
  for (const auto& name : found) std::cout << name << "\n";
  return 0;
}
```

Output

```text
data/0_customers/stream_000000.csv
data/0_customers/stream_000001.csv
data/0_customers/stream_000002.csv
data/0_customers/streams.csv
data/1_orders/stream_000000.csv
data/1_orders/stream_000001.csv
data/1_orders/stream_000002.csv
data/1_orders/streams.csv
data/2_cities/stream_000000.csv
data/2_cities/stream_000001.csv
data/2_cities/streams.csv
index.csv
links.csv
plans.csv
types.csv
```
<!-- /example -->

### Example 5

Saving over an earlier copy replaces it.

<!-- example: bundle/reference/locus/save_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <algorithm>
#include <filesystem>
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
  data.save("workspace");
  data.head(1).save("workspace");
  const auto back = Locus::read("workspace");
  std::cout << back.ntables() << "\n";
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 6

An error: a workspace without a value cannot be saved.

<!-- example: bundle/reference/locus/save_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <algorithm>
#include <filesystem>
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
    data.save("workspace");
  } catch (const pluss::Error& e) {
    std::cout << "save: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
save: Locus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`read`](read.md): restore a saved workspace
- [`load`](load.md): start a workspace from raw files
- [`fingerprint`](fingerprint.md): tell whether a saved copy is current

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="run.html">
    <span class="label">Previous</span>
    <span class="title">run</span>
  </a>
  <a class="next-link" href="scan.html">
    <span class="label">Next</span>
    <span class="title">scan</span>
  </a>
</div>

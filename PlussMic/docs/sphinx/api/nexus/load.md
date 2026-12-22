<!-- pluss-hand-authored -->

# Nexus::load

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
static pluss::bundle::Nexus pluss::bundle::Nexus::load(std::string_view directory, const pluss::bundle::nexus::LoadOptions& options = {})
```

## What It Does

Starts a nexus from the tabular files of a directory: one table for each file, named by the file name. It reads CSV, text, JSON and Parquet files, reading several at once unless told not to. It does not restore a saved nexus: for that use [`read`](read.md).

## Parameters

| Parameter | Meaning |
|---|---|
| `directory` | The folder to scan. |
| `options` | A `LoadOptions`; see the fields below. |

### LoadOptions

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `load` | ``std::vector<std::string>`` | `empty` | Only these tables, named by table name or file name. Cannot be combined with `ignore`. |
| `ignore` | ``std::vector<std::string>`` | `empty` | All but these tables. Cannot be combined with `load`. |
| `formats` | ``std::vector<std::string>`` | ``csv`, `txt`, `json`, `parquet`` | The kinds of file to read. `parquet` covers `.parquet` and `.pq`. |
| `recursive` | ``bool`` | `false` | Go down into the folders of the directory. |
| `keep_extension` | ``bool`` | `false` | Name a table `orders.csv` instead of `orders`. |
| `parallel` | ``bool`` | `true` | Read several files at once. |
| `max_workers` | ``std::optional<std::size_t>`` | `empty` | The most files read at once; left empty, a number is chosen from the machine. |
| `config` | ``pluss::loader::Config`` | `empty` | Settings handed to the file readers, such as the separator of a text file. |

## Returns

A `Nexus` with one table for each file loaded, in the order of the file names.

## Errors

Raises `pluss::Error` when the directory is not there, when `load` and `ignore` are both given, when two files give the same table name, and when a file cannot be read.

## Practical Examples

### Example 1

Every file of a directory.

<!-- example: bundle/reference/nexus/load_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <algorithm>
#include <filesystem>
#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  std::filesystem::create_directories("raw");
  DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}}).save_csv("raw/customers.csv");
  DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}}).save_csv("raw/orders.csv");
  DataFrame({{"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Shelf(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}}).save_json("raw/cities.json");
  const auto data = Nexus::load("raw");
  for (const auto& key : data.keys()) std::cout << key << "\n";
  return 0;
}
```

Output

```text
cities
customers
orders
```
<!-- /example -->

### Example 2

Only the tables named in `load`.

<!-- example: bundle/reference/nexus/load_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <algorithm>
#include <filesystem>
#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;
using pluss::bundle::nexus::LoadOptions;

int main() {
  std::filesystem::create_directories("raw");
  DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}}).save_csv("raw/customers.csv");
  DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}}).save_csv("raw/orders.csv");
  DataFrame({{"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Shelf(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}}).save_json("raw/cities.json");
  LoadOptions options;
  options.load = {"customers", "orders"};
  const auto data = Nexus::load("raw", options);
  for (const auto& key : data.keys()) std::cout << key << "\n";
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

Everything but the tables named in `ignore`.

<!-- example: bundle/reference/nexus/load_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <algorithm>
#include <filesystem>
#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;
using pluss::bundle::nexus::LoadOptions;

int main() {
  std::filesystem::create_directories("raw");
  DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}}).save_csv("raw/customers.csv");
  DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}}).save_csv("raw/orders.csv");
  DataFrame({{"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Shelf(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}}).save_json("raw/cities.json");
  LoadOptions options;
  options.ignore = {"cities"};
  const auto data = Nexus::load("raw", options);
  for (const auto& key : data.keys()) std::cout << key << "\n";
  return 0;
}
```

Output

```text
customers
orders
```
<!-- /example -->

### Example 4

Only some formats.

<!-- example: bundle/reference/nexus/load_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <algorithm>
#include <filesystem>
#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;
using pluss::bundle::nexus::LoadOptions;

int main() {
  std::filesystem::create_directories("raw");
  DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}}).save_csv("raw/customers.csv");
  DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}}).save_csv("raw/orders.csv");
  DataFrame({{"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Shelf(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}}).save_json("raw/cities.json");
  LoadOptions options;
  options.formats = {"csv"};
  const auto data = Nexus::load("raw", options);
  for (const auto& key : data.keys()) std::cout << key << "\n";
  return 0;
}
```

Output

```text
customers
orders
```
<!-- /example -->

### Example 5

Keep the extension in the name.

<!-- example: bundle/reference/nexus/load_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <algorithm>
#include <filesystem>
#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;
using pluss::bundle::nexus::LoadOptions;

int main() {
  std::filesystem::create_directories("raw");
  DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}}).save_csv("raw/customers.csv");
  DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}}).save_csv("raw/orders.csv");
  DataFrame({{"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Shelf(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}}).save_json("raw/cities.json");
  LoadOptions options;
  options.keep_extension = true;
  const auto data = Nexus::load("raw", options);
  for (const auto& key : data.keys()) std::cout << key << "\n";
  return 0;
}
```

Output

```text
cities.json
customers.csv
orders.csv
```
<!-- /example -->

### Example 6

Go down into folders.

<!-- example: bundle/reference/nexus/load_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <algorithm>
#include <filesystem>
#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;
using pluss::bundle::nexus::LoadOptions;

int main() {
  std::filesystem::create_directories("raw");
  DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}}).save_csv("raw/customers.csv");
  DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}}).save_csv("raw/orders.csv");
  DataFrame({{"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Shelf(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}}).save_json("raw/cities.json");
  std::filesystem::create_directories("raw/more");
  DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}}).save_csv("raw/more/archive.csv");
  LoadOptions options;
  options.recursive = true;
  const auto data = Nexus::load("raw", options);
  std::cout << data.size() << "\n";
  std::cout << std::boolalpha << data.has("archive") << "\n";
  return 0;
}
```

Output

```text
4
true
```
<!-- /example -->

### Example 7

Without recursion the folders are left alone.

<!-- example: bundle/reference/nexus/load_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <algorithm>
#include <filesystem>
#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  std::filesystem::create_directories("raw");
  DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}}).save_csv("raw/customers.csv");
  DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}}).save_csv("raw/orders.csv");
  DataFrame({{"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Shelf(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}}).save_json("raw/cities.json");
  std::filesystem::create_directories("raw/more");
  DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}}).save_csv("raw/more/archive.csv");
  const auto data = Nexus::load("raw");
  std::cout << data.size() << "\n";
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 8

One file at a time.

<!-- example: bundle/reference/nexus/load_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <algorithm>
#include <filesystem>
#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;
using pluss::bundle::nexus::LoadOptions;

int main() {
  std::filesystem::create_directories("raw");
  DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}}).save_csv("raw/customers.csv");
  DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}}).save_csv("raw/orders.csv");
  DataFrame({{"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Shelf(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}}).save_json("raw/cities.json");
  LoadOptions options;
  options.parallel = false;
  const auto data = Nexus::load("raw", options);
  std::cout << data.size() << "\n";
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 9

At most two files at a time.

<!-- example: bundle/reference/nexus/load_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <algorithm>
#include <filesystem>
#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;
using pluss::bundle::nexus::LoadOptions;

int main() {
  std::filesystem::create_directories("raw");
  DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}}).save_csv("raw/customers.csv");
  DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}}).save_csv("raw/orders.csv");
  DataFrame({{"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Shelf(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}}).save_json("raw/cities.json");
  LoadOptions options;
  options.max_workers = 2;
  const auto data = Nexus::load("raw", options);
  std::cout << data.size() << "\n";
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 10

Settings passed to the file readers: a semicolon as the separator.

<!-- example: bundle/reference/nexus/load_10.cpp -->
```cpp
#include <pluss/pluss.h>

#include <algorithm>
#include <filesystem>
#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;
using pluss::bundle::nexus::LoadOptions;

int main() {
  std::filesystem::create_directories("raw");
  pluss::table::DataFrame({{"id", Shelf(pluss::make_series({1.0, 2.0}))}, {"label", Shelf(pluss::make_note({"a", "b"}))}}).save_csv("raw/codes.csv", pluss::loader::Config{{"sep", ";"}});
  LoadOptions options;
  options.config = pluss::loader::Config{{"sep", ";"}};
  const auto data = Nexus::load("raw", options);
  std::cout << data.frame("codes").nfeatures() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 11

An error: `load` and `ignore` together.

<!-- example: bundle/reference/nexus/load_11.cpp -->
```cpp
#include <pluss/pluss.h>

#include <algorithm>
#include <filesystem>
#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;
using pluss::bundle::nexus::LoadOptions;

int main() {
  std::filesystem::create_directories("raw");
  DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}}).save_csv("raw/customers.csv");
  DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}}).save_csv("raw/orders.csv");
  DataFrame({{"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Shelf(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}}).save_json("raw/cities.json");
  LoadOptions options;
  options.load = {"orders"};
  options.ignore = {"cities"};
  try {
    const auto data = Nexus::load("raw", options);
  } catch (const pluss::Error& e) {
    std::cout << "load: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
load: Nexus::load: choose either LoadOptions.load or LoadOptions.ignore, not both
```
<!-- /example -->

### Example 12

An error: a folder that is not there.

<!-- example: bundle/reference/nexus/load_12.cpp -->
```cpp
#include <pluss/pluss.h>

#include <algorithm>
#include <filesystem>
#include <iostream>

using pluss::bundle::Nexus;

int main() {
  try {
    const auto data = Nexus::load("nowhere");
  } catch (const pluss::Error& e) {
    std::cout << "load: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
load: Nexus::load: directory 'nowhere' does not exist
```
<!-- /example -->

## See Also

- [`read`](read.md): restore a saved nexus
- [`save`](save.md): write a nexus
- [`add_relationship`](add_relationship.md): declare how the loaded tables relate

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="links.html">
    <span class="label">Previous</span>
    <span class="title">links</span>
  </a>
  <a class="next-link" href="map_frames.html">
    <span class="label">Next</span>
    <span class="title">map_frames</span>
  </a>
</div>

<!-- pluss-hand-authored -->

# Nexus::inject, Nexus::inject_

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
pluss::bundle::Nexus pluss::bundle::Nexus::inject(std::string_view key, const pluss::table::DataFrame& frame) const
pluss::bundle::Nexus pluss::bundle::Nexus::inject(std::initializer_list<std::pair<std::string_view, pluss::table::DataFrame>> tables) const
pluss::bundle::Nexus pluss::bundle::Nexus::inject(const pluss::table::DataFrame& frame) const
pluss::bundle::Nexus pluss::bundle::Nexus::inject(std::initializer_list<pluss::table::DataFrame> tables) const
pluss::bundle::Nexus pluss::bundle::Nexus::inject(const pluss::table::Atlas& atlas) const
pluss::bundle::Nexus& pluss::bundle::Nexus::inject_(std::string_view key, const pluss::table::DataFrame& frame)
pluss::bundle::Nexus& pluss::bundle::Nexus::inject_(std::initializer_list<std::pair<std::string_view, pluss::table::DataFrame>> tables)
pluss::bundle::Nexus& pluss::bundle::Nexus::inject_(const pluss::table::DataFrame& frame)
pluss::bundle::Nexus& pluss::bundle::Nexus::inject_(std::initializer_list<pluss::table::DataFrame> tables)
pluss::bundle::Nexus& pluss::bundle::Nexus::inject_(const pluss::table::Atlas& atlas)
```

## What It Does

Adds tables to the nexus. `inject` returns a new nexus and leaves this one as it was; `inject_` changes this nexus in place and returns it. A table can be added under a name, as a brace list of name and table pairs, as a table that is given a generated name (`table_0`, `table_1`, ...), as a brace list of such tables, or as an `Atlas`, whose frames are named by its depth labels when it has them and by generated names when it has not. A name that is already taken is refused: injection never replaces a table; use [`apply`](apply.md) for that.

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The name for the new table. |
| `tables` | A brace list of `{name, table}` pairs, or of tables. |
| `frame` | A table to add under a generated name. |
| `atlas` | An `Atlas` whose frames are added. |

## Returns

A `Nexus` with the tables added (`inject`), or a reference to this nexus (`inject_`).

## Errors

Raises `pluss::Error` when a name is empty or already taken, when a table is not defined, and when the nexus was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

One table under a name.

<!-- example: bundle/reference/nexus/inject_1.cpp -->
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
  {
    const auto kept = data.inject("items", DataFrame({{"item", Shelf(pluss::make_note({"pen", "ink"}))}, {"price", Shelf(pluss::make_series({2.0, 5.0}))}}));
    for (const auto& key : kept.keys()) std::cout << key << "\n";
  }
  return 0;
}
```

Output

```text
customers
orders
items
```
<!-- /example -->

### Example 2

Several tables as name and table pairs.

<!-- example: bundle/reference/nexus/inject_2.cpp -->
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
  {
    const auto kept = data.inject({{"items", DataFrame({{"item", Shelf(pluss::make_note({"pen", "ink"}))}, {"price", Shelf(pluss::make_series({2.0, 5.0}))}})}, {"cities", DataFrame({{"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Shelf(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}})}});
    for (const auto& key : kept.keys()) std::cout << key << "\n";
  }
  return 0;
}
```

Output

```text
customers
orders
items
cities
```
<!-- /example -->

### Example 3

A table with a title is still named by the nexus, not by its title.

<!-- example: bundle/reference/nexus/inject_3.cpp -->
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
  {
    const auto kept = data.inject(DataFrame({{"city", Shelf(pluss::make_note({"Accra", "Tema"}))}}).title("shops"));
    for (const auto& key : kept.keys()) std::cout << key << "\n";
  }
  return 0;
}
```

Output

```text
customers
orders
table_0
```
<!-- /example -->

### Example 4

A table given alone gets a generated name.

<!-- example: bundle/reference/nexus/inject_4.cpp -->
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
  {
    const auto kept = data.inject(DataFrame({{"item", Shelf(pluss::make_note({"pen", "ink"}))}, {"price", Shelf(pluss::make_series({2.0, 5.0}))}}));
    for (const auto& key : kept.keys()) std::cout << key << "\n";
  }
  return 0;
}
```

Output

```text
customers
orders
table_0
```
<!-- /example -->

### Example 5

Several untitled tables get consecutive generated names.

<!-- example: bundle/reference/nexus/inject_5.cpp -->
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
  {
    const auto kept = data.inject({DataFrame({{"item", Shelf(pluss::make_note({"pen", "ink"}))}, {"price", Shelf(pluss::make_series({2.0, 5.0}))}}), DataFrame({{"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Shelf(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}})});
    for (const auto& key : kept.keys()) std::cout << key << "\n";
  }
  return 0;
}
```

Output

```text
customers
orders
table_0
table_1
```
<!-- /example -->

### Example 6

An atlas with depth labels adds one table for each frame, named by the labels.

<!-- example: bundle/reference/nexus/inject_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;
using pluss::table::Atlas;

int main() {
  const auto data = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  const auto atlas = pluss::table::Atlas({
      DataFrame({{"a", Shelf(pluss::make_series({1.0, 2.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({3.0, 4.0}))}}),
  }, Shelf(pluss::make_note({"mon", "tue"})));
  {
    const auto kept = data.inject(atlas);
    for (const auto& key : kept.keys()) std::cout << key << "\n";
  }
  return 0;
}
```

Output

```text
customers
orders
mon
tue
```
<!-- /example -->

### Example 7

An atlas without labels gets generated names.

<!-- example: bundle/reference/nexus/inject_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;
using pluss::table::Atlas;

int main() {
  const auto data = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  const auto atlas = pluss::table::Atlas({
      DataFrame({{"a", Shelf(pluss::make_series({1.0, 2.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({3.0, 4.0}))}}),
  });
  {
    const auto kept = data.inject(atlas);
    for (const auto& key : kept.keys()) std::cout << key << "\n";
  }
  return 0;
}
```

Output

```text
customers
orders
table_0
table_1
```
<!-- /example -->

### Example 8

In place with `inject_`: the nexus itself grows.

<!-- example: bundle/reference/nexus/inject_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  auto data = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
  });
  data.inject_("orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}}));
  {
    const auto kept = data;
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

### Example 9

The original is untouched by `inject`.

<!-- example: bundle/reference/nexus/inject_9.cpp -->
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
  const auto bigger = data.inject("items", DataFrame({{"item", Shelf(pluss::make_note({"pen", "ink"}))}, {"price", Shelf(pluss::make_series({2.0, 5.0}))}}));
  std::cout << data.size() << "\n";
  std::cout << bigger.size() << "\n";
  return 0;
}
```

Output

```text
2
3
```
<!-- /example -->

### Example 10

An error: the name is already taken.

<!-- example: bundle/reference/nexus/inject_10.cpp -->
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
    std::cout << data.inject("orders", DataFrame({{"item", Shelf(pluss::make_note({"pen", "ink"}))}, {"price", Shelf(pluss::make_series({2.0, 5.0}))}})).size() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "inject: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
inject: Nexus::inject: duplicate key 'orders'. Each name may appear only once: rename one of them, or drop the extra one.
```
<!-- /example -->

### Example 11

An error: the name is empty.

<!-- example: bundle/reference/nexus/inject_11.cpp -->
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
    std::cout << data.inject("", DataFrame({{"item", Shelf(pluss::make_note({"pen", "ink"}))}, {"price", Shelf(pluss::make_series({2.0, 5.0}))}})).size() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "inject: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
inject: Nexus::inject: key cannot be empty
```
<!-- /example -->

### Example 12

An error: a nexus without a value cannot be used.

<!-- example: bundle/reference/nexus/inject_12.cpp -->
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
    std::cout << data.inject("items", DataFrame({{"item", Shelf(pluss::make_note({"pen", "ink"}))}, {"price", Shelf(pluss::make_series({2.0, 5.0}))}})).size() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "inject: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
inject: Nexus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`apply`](apply.md): replace a table that is there
- [`rename`](rename.md): change a name
- [`from_atlas`](from_atlas.md): start a nexus from an atlas

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="head.html">
    <span class="label">Previous</span>
    <span class="title">head</span>
  </a>
  <a class="next-link" href="invalid.html">
    <span class="label">Next</span>
    <span class="title">invalid</span>
  </a>
</div>

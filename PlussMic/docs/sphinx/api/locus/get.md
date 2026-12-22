<!-- pluss-hand-authored -->

# Locus::get

[Back to Locus API Reference](../../locus_api_reference)

## Signature

```cpp
std::optional<pluss::kindle::Catalog> pluss::bundle::Locus::get(std::string_view name) const
```

## What It Does

Looks a table up by name and gives it back inside a `std::optional`: empty when there is no such table. Use it where a missing table is an ordinary answer; [`catalog`](catalog.md) raises instead.

## Parameters

| Parameter | Meaning |
|---|---|
| `name` | The table name. |

## Returns

A `std::optional<Catalog>`: the table, or no value.

## Errors

Raises `pluss::Error` when the workspace was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A table that is there.

<!-- example: bundle/reference/locus/get_1.cpp -->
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
  std::cout << data.get("orders").value().maxentries() << "\n";
  return 0;
}
```

Output

```text
4
```
<!-- /example -->

### Example 2

A table that is not there gives no value.

<!-- example: bundle/reference/locus/get_2.cpp -->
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
  std::cout << std::boolalpha << (data.get("items").has_value()) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 3

Branch on the answer.

<!-- example: bundle/reference/locus/get_3.cpp -->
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
  if (const auto table = data.get("customers")) {
    std::cout << table->nkeys() << " streams\n";
  } else {
    std::cout << "no such table\n";
  }
  return 0;
}
```

Output

```text
3 streams
```
<!-- /example -->

### Example 4

A dropped table is no longer found.

<!-- example: bundle/reference/locus/get_4.cpp -->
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
  std::cout << std::boolalpha << (data.drop({"orders"}).get("orders").has_value()) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 5

An error: a workspace without a value cannot be used.

<!-- example: bundle/reference/locus/get_5.cpp -->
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
    std::cout << data.get("orders").has_value() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "get: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
get: Locus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`catalog`](catalog.md): the lookup that raises
- [`has`](has.md): a yes or no answer

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="from_nexus.html">
    <span class="label">Previous</span>
    <span class="title">from_nexus</span>
  </a>
  <a class="next-link" href="grain_audit.html">
    <span class="label">Next</span>
    <span class="title">grain_audit</span>
  </a>
</div>

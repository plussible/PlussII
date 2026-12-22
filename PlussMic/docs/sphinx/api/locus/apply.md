<!-- pluss-hand-authored -->

# Locus::apply, Locus::apply_

[Back to Locus API Reference](../../locus_api_reference)

## Signature

```cpp
pluss::bundle::Locus pluss::bundle::Locus::apply(std::string_view name, const CatalogFn& fn) const
pluss::bundle::Locus& pluss::bundle::Locus::apply_(std::string_view name, const CatalogFn& fn)
```

## What It Does

Replaces one table by the result of a function that receives it. `apply` returns a new workspace and leaves this one as it was; `apply_` changes this workspace in place and returns it.

## Parameters

| Parameter | Meaning |
|---|---|
| `name` | The table to replace. |
| `fn` | A function from the table to its replacement. |

## Returns

A `Locus` with that table replaced (`apply`), or a reference to this workspace (`apply_`).

## Errors

Raises `pluss::Error` when the table is not in the workspace, when the function is empty or returns an undefined table, and when the workspace was declared without a value.

## Practical Examples

### Example 1

Keep the first two records of one table.

<!-- example: bundle/reference/locus/apply_1.cpp -->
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
  std::cout << data.apply("orders", [](const Catalog& table) { return table.head(2); }).catalog("orders") << "\n";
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
```
<!-- /example -->

### Example 2

The other tables are untouched.

<!-- example: bundle/reference/locus/apply_2.cpp -->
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
  std::cout << data.apply("orders", [](const Catalog& table) { return table.head(2); }).catalog("customers").maxentries() << "\n";
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 3

The original is untouched by `apply`.

<!-- example: bundle/reference/locus/apply_3.cpp -->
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
  const auto shorter = data.apply("orders", [](const Catalog& table) { return table.head(2); });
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

### Example 4

In place with `apply_`.

<!-- example: bundle/reference/locus/apply_4.cpp -->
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
  data.apply_("orders", [](const Catalog& table) { return table.head(2); });
  std::cout << data.catalog("orders").maxentries() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 5

The function may return a table of another shape.

<!-- example: bundle/reference/locus/apply_5.cpp -->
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
  std::cout << data.apply("orders", [](const Catalog& table) { return table.keys({"total"}); }).catalog("orders") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [total]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
total                    | Series       | Series[float64]  | 4       | [25, 40, 15, 30]                                 
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: a table that is not there.

<!-- example: bundle/reference/locus/apply_6.cpp -->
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
    std::cout << data.apply("items", [](const Catalog& table) { return table.head(2); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "apply: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
apply: Locus::apply: unknown catalog 'items'
```
<!-- /example -->

### Example 7

An error: an empty function.

<!-- example: bundle/reference/locus/apply_7.cpp -->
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
    std::cout << data.apply("orders", std::function<Catalog(const Catalog&)>{}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "apply: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
apply: Locus::apply: callback is empty. Pass a function here, such as a lambda: [](const auto& x) { return ...; }.
```
<!-- /example -->

### Example 8

An error: the function returns an undefined table.

<!-- example: bundle/reference/locus/apply_8.cpp -->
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
    std::cout << data.apply("orders", [](const Catalog&) { return Catalog(); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "apply: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
apply: Locus::apply: callback returned an undefined Catalog
```
<!-- /example -->

### Example 9

An error: a workspace without a value cannot be used.

<!-- example: bundle/reference/locus/apply_9.cpp -->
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
    std::cout << data.apply("orders", [](const Catalog& table) { return table.head(2); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "apply: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
apply: Locus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`apply_all`](apply_all.md): the same function on every table
- [`with`](with.md): put a table there directly
- [`inject`](inject.md): add a new table

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="add_relationship.html">
    <span class="label">Previous</span>
    <span class="title">add_relationship</span>
  </a>
  <a class="next-link" href="apply_all.html">
    <span class="label">Next</span>
    <span class="title">apply_all</span>
  </a>
</div>

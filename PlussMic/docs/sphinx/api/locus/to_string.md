<!-- pluss-hand-authored -->

# Locus::to_string

[Back to Locus API Reference](../../locus_api_reference)

## Signature

```cpp
std::string pluss::bundle::Locus::to_string() const
```

## What It Does

Gives the workspace as text: the number of tables and, for each, its name, cases and features. The text ends with a line break, and `operator<<` writes exactly this text.

## Parameters

None.

## Returns

A `std::string`.

## Errors

None: a workspace declared without a value gives the text of an undefined workspace.

## Practical Examples

### Example 1

The text of a three-table workspace.

<!-- example: bundle/reference/locus/to_string_1.cpp -->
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
  std::cout << data.to_string() << "\n";
  return 0;
}
```

Output

```text
Locus(3 catalogs, 0 links)
  customers: [3 streams x 3 rows]
  orders: [3 streams x 4 rows]
  cities: [2 streams x 3 rows]
```
<!-- /example -->

### Example 2

`operator<<` writes the same text.

<!-- example: bundle/reference/locus/to_string_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <sstream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"customers", Catalog({{"customer_id", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Stream(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", Catalog({{"order_id", Stream(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Stream(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Stream(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  std::ostringstream text;
  text << data;
  std::cout << std::boolalpha << (text.str() == data.to_string()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 3

A workspace with no tables.

<!-- example: bundle/reference/locus/to_string_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;

int main() {
  const auto data = Locus(std::vector<std::pair<std::string, Catalog>>{});
  std::cout << data.to_string() << "\n";
  return 0;
}
```

Output

```text
Locus(0 catalogs, 0 links)
```
<!-- /example -->

### Example 4

A workspace without a value gives the text of an undefined workspace.

<!-- example: bundle/reference/locus/to_string_4.cpp -->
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
  std::cout << data.to_string() << "\n";
  return 0;
}
```

Output

```text
Locus(undefined)
```
<!-- /example -->

## See Also

- [`show`](show.md): write the text to a stream

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tail.html">
    <span class="label">Previous</span>
    <span class="title">tail</span>
  </a>
  <a class="next-link" href="unique.html">
    <span class="label">Next</span>
    <span class="title">unique</span>
  </a>
</div>

<!-- pluss-hand-authored -->

# Nexus::ntables

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
std::int64_t pluss::bundle::Nexus::ntables() const
```

## What It Does

Counts the tables in the nexus. It is [`size`](size.md) under the name the other `n` counts use.

## Parameters

None.

## Returns

An `int64_t`: the number of tables, 0 for a nexus with none.

## Errors

Raises `pluss::Error` when the nexus was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Two tables.

<!-- example: bundle/reference/nexus/ntables_1.cpp -->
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
  std::cout << data.ntables() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 2

Three tables.

<!-- example: bundle/reference/nexus/ntables_2.cpp -->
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
      {"cities", DataFrame({{"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Shelf(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}})},
  });
  std::cout << data.ntables() << "\n";
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 3

A nexus with no tables.

<!-- example: bundle/reference/nexus/ntables_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;

int main() {
  const auto data = Nexus(std::vector<std::pair<std::string, DataFrame>>{});
  std::cout << data.ntables() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 4

Keeping fewer tables shrinks the count.

<!-- example: bundle/reference/nexus/ntables_4.cpp -->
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
      {"cities", DataFrame({{"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}, {"region", Shelf(pluss::make_note({"Greater Accra", "Greater Accra", "Ashanti"}))}})},
  });
  std::cout << data.head(1).ntables() << "\n";
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 5

An error: a nexus without a value cannot be used.

<!-- example: bundle/reference/nexus/ntables_5.cpp -->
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
    std::cout << data.ntables() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ntables: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ntables: Nexus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`size`](size.md): the same count
- [`keys`](keys.md): the names behind it
- [`empty`](empty.md): whether it is zero

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nrelationships.html">
    <span class="label">Previous</span>
    <span class="title">nrelationships</span>
  </a>
  <a class="next-link" href="orphans.html">
    <span class="label">Next</span>
    <span class="title">orphans</span>
  </a>
</div>

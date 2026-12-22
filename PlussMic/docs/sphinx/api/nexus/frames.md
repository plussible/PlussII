<!-- pluss-hand-authored -->

# Nexus::frames

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
const std::vector<pluss::table::DataFrame>& pluss::bundle::Nexus::frames() const
```

## What It Does

Gives every table, in the same order as [`keys`](keys.md).

## Parameters

None.

## Returns

A `const std::vector<DataFrame>&`.

## Errors

Raises `pluss::Error` when the nexus was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Loop over the tables.

<!-- example: bundle/reference/nexus/frames_1.cpp -->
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
  for (const auto& table : data.frames()) {
    std::cout << table.ncases() << " cases, " << table.nfeatures() << " features\n";
  }
  return 0;
}
```

Output

```text
3 cases, 3 features
4 cases, 3 features
```
<!-- /example -->

### Example 2

The count is the size.

<!-- example: bundle/reference/nexus/frames_2.cpp -->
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
  std::cout << data.frames().size() << "\n";
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 3

A nexus with no tables gives an empty vector.

<!-- example: bundle/reference/nexus/frames_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;

int main() {
  const auto data = Nexus(std::vector<std::pair<std::string, DataFrame>>{});
  std::cout << std::boolalpha << (data.frames().empty()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 4

The tables line up with the names.

<!-- example: bundle/reference/nexus/frames_4.cpp -->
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
  for (std::size_t i = 0; i < data.keys().size(); ++i) {
    std::cout << data.keys()[i] << ": " << data.frames()[i].ncases() << "\n";
  }
  return 0;
}
```

Output

```text
customers: 3
orders: 4
```
<!-- /example -->

### Example 5

An error: a nexus without a value cannot be used.

<!-- example: bundle/reference/nexus/frames_5.cpp -->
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
    std::cout << data.frames().size() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "frames: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
frames: Nexus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`keys`](keys.md): the names that go with them
- [`frame`](frame.md): one table by name or position

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="frame.html">
    <span class="label">Previous</span>
    <span class="title">frame</span>
  </a>
  <a class="next-link" href="from.html">
    <span class="label">Next</span>
    <span class="title">from</span>
  </a>
</div>

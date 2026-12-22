<!-- pluss-hand-authored -->

# Nexus::to_atlas

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::bundle::Nexus::to_atlas(std::initializer_list<std::string_view> keys, std::optional<pluss::table::Shelf> labels = std::nullopt) const
pluss::table::Atlas pluss::bundle::Nexus::to_atlas(pluss::msharp::RangeView::Of<std::string_view> keys, std::optional<pluss::table::Shelf> labels = std::nullopt) const
template <typename NameRange> pluss::table::Atlas pluss::bundle::Nexus::to_atlas(const NameRange& keys, std::optional<pluss::table::Shelf> labels = std::nullopt) const
```

## What It Does

Stacks tables of the nexus into an `Atlas`, one frame for each table, in the order of the keys. The tables must have the same shape, as every atlas does. The labels, when given, become the depth labels.

## Parameters

| Parameter | Meaning |
|---|---|
| `keys` | The tables to stack, as a brace list, a vector or a `RangeView` of names. |
| `labels` | A `Shelf` with one label for each table; left out, the atlas has no depth labels. |

## Returns

An `Atlas` with one frame for each key named.

## Errors

Raises `pluss::Error` when a table is not in the nexus, when the tables do not share a shape, and when the nexus was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Two tables of the same shape.

<!-- example: bundle/reference/nexus/to_atlas_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"first", DataFrame({{"a", Shelf(pluss::make_series({1.0, 2.0}))}, {"b", Shelf(pluss::make_series({3.0, 4.0}))}})},
      {"second", DataFrame({{"a", Shelf(pluss::make_series({5.0, 6.0}))}, {"b", Shelf(pluss::make_series({7.0, 8.0}))}})},
  });
  std::cout << data.to_atlas({"first", "second"}).depth() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 2

Labels for the depth.

<!-- example: bundle/reference/nexus/to_atlas_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"first", DataFrame({{"a", Shelf(pluss::make_series({1.0, 2.0}))}, {"b", Shelf(pluss::make_series({3.0, 4.0}))}})},
      {"second", DataFrame({{"a", Shelf(pluss::make_series({5.0, 6.0}))}, {"b", Shelf(pluss::make_series({7.0, 8.0}))}})},
  });
  const auto labels = Shelf(pluss::make_note({"a", "b"}));
  const auto atlas = data.to_atlas({"first", "second"}, labels);
  std::cout << atlas.axis0_labels().has_value() << "\n";
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 3

A vector of names.

<!-- example: bundle/reference/nexus/to_atlas_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"first", DataFrame({{"a", Shelf(pluss::make_series({1.0, 2.0}))}, {"b", Shelf(pluss::make_series({3.0, 4.0}))}})},
      {"second", DataFrame({{"a", Shelf(pluss::make_series({5.0, 6.0}))}, {"b", Shelf(pluss::make_series({7.0, 8.0}))}})},
  });
  const std::vector<std::string_view> keys{"second", "first"};
  const auto atlas = data.to_atlas(keys);
  std::cout << atlas.depth() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 4

A range of names.

<!-- example: bundle/reference/nexus/to_atlas_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"first", DataFrame({{"a", Shelf(pluss::make_series({1.0, 2.0}))}, {"b", Shelf(pluss::make_series({3.0, 4.0}))}})},
      {"second", DataFrame({{"a", Shelf(pluss::make_series({5.0, 6.0}))}, {"b", Shelf(pluss::make_series({7.0, 8.0}))}})},
  });
  const std::vector<std::string_view> keys{"first"};
  const auto atlas = data.to_atlas(pluss::RangeView<std::string_view>(keys));
  std::cout << atlas.depth() << "\n";
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 5

An error: a table that is not in the nexus.

<!-- example: bundle/reference/nexus/to_atlas_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"first", DataFrame({{"a", Shelf(pluss::make_series({1.0, 2.0}))}, {"b", Shelf(pluss::make_series({3.0, 4.0}))}})},
      {"second", DataFrame({{"a", Shelf(pluss::make_series({5.0, 6.0}))}, {"b", Shelf(pluss::make_series({7.0, 8.0}))}})},
  });
  try {
    std::cout << data.to_atlas({"first", "third"}).depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "to_atlas: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
to_atlas: Nexus::to_atlas: unknown key 'third'
```
<!-- /example -->

### Example 6

An error: tables of different shapes.

<!-- example: bundle/reference/nexus/to_atlas_6.cpp -->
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
    std::cout << data.to_atlas({"customers", "orders"}).depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "to_atlas: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
to_atlas: Atlas: all frames must have identical row count (strict cube)
```
<!-- /example -->

### Example 7

An error: a nexus without a value cannot be used.

<!-- example: bundle/reference/nexus/to_atlas_7.cpp -->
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
    std::cout << data.to_atlas({"customers"}).depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "to_atlas: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
to_atlas: Nexus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`from_atlas`](from_atlas.md): the other way

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tail.html">
    <span class="label">Previous</span>
    <span class="title">tail</span>
  </a>
  <a class="next-link" href="to_string.html">
    <span class="label">Next</span>
    <span class="title">to_string</span>
  </a>
</div>

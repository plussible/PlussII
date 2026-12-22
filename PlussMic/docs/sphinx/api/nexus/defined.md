<!-- pluss-hand-authored -->

# Nexus::defined

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
bool pluss::bundle::Nexus::defined() const noexcept
```

## What It Does

Tells whether the nexus holds a value. A nexus whose value was moved to another variable holds none, and every other call on it raises. `defined()` is the one question that is safe to ask of it.

## Parameters

None.

## Returns

A `bool`: true when the nexus holds a value (even one with no tables).

## Errors

Does not raise.

## Practical Examples

### Example 1

A nexus built from tables is defined.

<!-- example: bundle/reference/nexus/defined_1.cpp -->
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
  std::cout << std::boolalpha << (data.defined()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

A nexus with no tables is still defined.

<!-- example: bundle/reference/nexus/defined_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;

int main() {
  const auto data = Nexus(std::vector<std::pair<std::string, DataFrame>>{});
  std::cout << std::boolalpha << (data.defined()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 3

After the value was moved away the original holds none.

<!-- example: bundle/reference/nexus/defined_3.cpp -->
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
  std::cout << std::boolalpha << (data.defined()) << "\n";
  std::cout << std::boolalpha << (taken.defined()) << "\n";
  return 0;
}
```

Output

```text
false
true
```
<!-- /example -->

### Example 4

Guarding a call that would raise.

<!-- example: bundle/reference/nexus/defined_4.cpp -->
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
  if (data.defined()) {
    std::cout << data.size() << "\n";
  } else {
    std::cout << "no value\n";
  }
  return 0;
}
```

Output

```text
no value
```
<!-- /example -->

## See Also

- [`unique`](unique.md): whether the handle is the only one
- [`empty`](empty.md): whether there are no tables

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="deduce.html">
    <span class="label">Previous</span>
    <span class="title">deduce</span>
  </a>
  <a class="next-link" href="detect_duplicates.html">
    <span class="label">Next</span>
    <span class="title">detect_duplicates</span>
  </a>
</div>

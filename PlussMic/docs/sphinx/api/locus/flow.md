<!-- pluss-hand-authored -->

# Locus::flow

[Back to Locus API Reference](../../locus_api_reference)

## Signature

```cpp
pluss::bundle::Locus pluss::bundle::Locus::flow(const std::function<pluss::bundle::Locus(const pluss::bundle::Locus&)>& fn) const
```

## What It Does

Hands the whole workspace to a function and returns what it gives back, so a chain of steps reads in order. Use it for a step that works on the workspace as a whole, such as [`select`](select.md) or [`join`](join.md); [`apply`](apply.md) and [`apply_all`](apply_all.md) are for steps on tables.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | A function from the workspace to a workspace. |

## Returns

The `Locus` the function returned.

## Errors

Raises `pluss::Error` when the function is empty, when it returns a workspace without a value, and when the workspace was declared without a value.

## Practical Examples

### Example 1

A step that keeps one table.

<!-- example: bundle/reference/locus/flow_1.cpp -->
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
  {
    const auto kept = data.flow([](const Locus& workspace) { return workspace.select({"orders"}); });
    for (const auto& key : kept.keys()) std::cout << key << "\n";
  }
  return 0;
}
```

Output

```text
orders
```
<!-- /example -->

### Example 2

The function can be named, so the chain reads in order.

<!-- example: bundle/reference/locus/flow_2.cpp -->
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
  const auto keep_orders = [](const Locus& workspace) { return workspace.select({"orders"}); };
  {
    const auto kept = data.flow(keep_orders).flow([](const Locus& workspace) { return workspace.rename("orders", "sales"); });
    for (const auto& key : kept.keys()) std::cout << key << "\n";
  }
  return 0;
}
```

Output

```text
sales
```
<!-- /example -->

### Example 3

The input is passed unchanged.

<!-- example: bundle/reference/locus/flow_3.cpp -->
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
  std::cout << data.flow([](const Locus& workspace) { return workspace; }).ntables() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 4

An error: an empty function.

<!-- example: bundle/reference/locus/flow_4.cpp -->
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
    std::cout << data.flow(std::function<Locus(const Locus&)>{}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "flow: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
flow: Locus::flow: callback is empty. Pass a function here, such as a lambda: [](const auto& x) { return ...; }.
```
<!-- /example -->

### Example 5

An error: a function that returns a workspace without a value.

<!-- example: bundle/reference/locus/flow_5.cpp -->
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
    std::cout << data.flow([](const Locus& workspace) { auto copy = workspace; const auto taken = std::move(copy); return copy; }).ntables() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "flow: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
flow: Locus::flow: callback returned an undefined Locus
```
<!-- /example -->

### Example 6

An error: a workspace without a value cannot be used.

<!-- example: bundle/reference/locus/flow_6.cpp -->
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
    std::cout << data.flow([](const Locus& workspace) { return workspace.select({"orders"}); }).ntables() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "flow: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
flow: Locus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`apply_all`](apply_all.md): a step on every table
- [`select`](select.md): keep tables by name

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fingerprint.html">
    <span class="label">Previous</span>
    <span class="title">fingerprint</span>
  </a>
  <a class="next-link" href="from.html">
    <span class="label">Next</span>
    <span class="title">from</span>
  </a>
</div>

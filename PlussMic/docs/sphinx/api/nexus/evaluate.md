<!-- pluss-hand-authored -->

# Nexus::evaluate

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
template <class Fn> auto pluss::bundle::Nexus::evaluate(std::string_view key, Fn&& fn) const
```

## What It Does

Reads one table without replacing it. The function receives the table and whatever it returns is returned as it is, such as a number or a column, so a single value does not have to be wrapped in a one-row frame. Use `apply` when the result should replace the table.

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The table to read. |
| `fn` | A function from the table to any result. |

## Returns

What `fn` returns.

## Errors

Raises `pluss::Error` when the table is not in the nexus, and when the nexus was declared without a value.

## Practical Examples

### Example 1

A single number from one table.

<!-- example: bundle/reference/nexus/evaluate_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}})},
      {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  std::cout << data.evaluate("orders", [](const DataFrame& table) { return table.features("total").sum(); }) << "\n";
  return 0;
}
```

Output

```text
pluss::Series(shape=[1], strides=[1], dtype=float64, platform=cpu, numel=1, contiguous=true)
data=[110]
```
<!-- /example -->

### Example 2

A column, and a count, each from its own table.

<!-- example: bundle/reference/nexus/evaluate_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}})},
      {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  std::cout << data.evaluate("orders", [](const DataFrame& table) { return table.features("total"); }) << "\n";
  std::cout << data.evaluate("customers", [](const DataFrame& table) { return table.ncases(); }) << "\n";
  return 0;
}
```

Output

```text
0  25
1  40
2  15
3  30
Name: total, ptype: Series

3
```
<!-- /example -->

### Example 3

An error: the table is not in the nexus.

<!-- example: bundle/reference/nexus/evaluate_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Nexus({
      {"customers", DataFrame({{"customer_id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Shelf(pluss::make_note({"Ada", "Ben", "Cy"}))}})},
      {"orders", DataFrame({{"order_id", Shelf(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Shelf(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Shelf(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  try {
    data.evaluate("invoices", [](const DataFrame& table) { return table.ncases(); });
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
Nexus::evaluate: unknown key 'invoices'
```
<!-- /example -->

## See Also

- [`Nexus::apply`](apply.md): replace a table by the result of a function.

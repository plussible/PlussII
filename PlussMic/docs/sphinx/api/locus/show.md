<!-- pluss-hand-authored -->

# Locus::show

[Back to Locus API Reference](../../locus_api_reference)

## Signature

```cpp
void pluss::bundle::Locus::show(std::ostream& os) const
void pluss::bundle::Locus::show() const
```

## What It Does

Writes the text of the workspace, the same as [`to_string`](to_string.md), to a stream: to standard output when no stream is given.

## Parameters

| Parameter | Meaning |
|---|---|
| `os` | The output stream to write the text to; standard output when left out. |

## Returns

Nothing (`void`).

## Errors

None: a workspace declared without a value shows as undefined.

## Practical Examples

### Example 1

Write the text to standard output.

<!-- example: bundle/reference/locus/show_1.cpp -->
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
  data.show();
  return 0;
}
```

Output

```text
Locus(2 catalogs, 0 links)
  customers: [3 streams x 3 rows]
  orders: [3 streams x 4 rows]
```
<!-- /example -->

### Example 2

To a stream.

<!-- example: bundle/reference/locus/show_2.cpp -->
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
  data.show(std::cout);
  return 0;
}
```

Output

```text
Locus(2 catalogs, 0 links)
  customers: [3 streams x 3 rows]
  orders: [3 streams x 4 rows]
```
<!-- /example -->

### Example 3

Write to any output stream, here a string buffer.

<!-- example: bundle/reference/locus/show_3.cpp -->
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
  data.show(text);
  std::cout << text.str().size() << "\n";
  return 0;
}
```

Output

```text
92
```
<!-- /example -->

### Example 4

A workspace without a value shows as undefined.

<!-- example: bundle/reference/locus/show_4.cpp -->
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
  data.show(std::cout);
  return 0;
}
```

Output

```text
Locus(undefined)
```
<!-- /example -->

## See Also

- [`to_string`](to_string.md): the text as a string

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="shape.html">
    <span class="label">Previous</span>
    <span class="title">shape</span>
  </a>
  <a class="next-link" href="store.html">
    <span class="label">Next</span>
    <span class="title">store</span>
  </a>
</div>

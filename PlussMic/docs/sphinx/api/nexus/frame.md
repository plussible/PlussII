<!-- pluss-hand-authored -->

# Nexus::frame

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
pluss::table::DataFrame pluss::bundle::Nexus::frame(std::string_view key) const
pluss::table::DataFrame pluss::bundle::Nexus::frame(std::int64_t index) const
```

## What It Does

Gives one table, by name or by position. The name form raises when no table has that name; the position form counts from 0, and a negative position counts from the end.

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The table name. |
| `index` | The table position, from 0; negative counts from the end. |

## Returns

The `DataFrame` of that table.

## Errors

Raises `pluss::Error` when the name is not in the nexus, when the position is outside it, and when the nexus was declared without a value.

## Practical Examples

### Example 1

A table by name.

<!-- example: bundle/reference/nexus/frame_1.cpp -->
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
  std::cout << data.frame("orders") << "\n";
  return 0;
}
```

Output

```text
===================================
     | order_id  customer_id  total
-----------------------------------
0    | 10        1            25   
1    | 11        1            40   
2    | 12        2            15   
3    | 13        2            30   
-----------------------------------
[4 cs x 3 feat]
```
<!-- /example -->

### Example 2

A table by position.

<!-- example: bundle/reference/nexus/frame_2.cpp -->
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
  std::cout << data.frame(0) << "\n";
  return 0;
}
```

Output

```text
================================
     | customer_id  name  city  
--------------------------------
0    | 1            Ada   Accra 
1    | 2            Ben   Tema  
2    | 3            Cy    Kumasi
--------------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 3

A negative position counts from the end.

<!-- example: bundle/reference/nexus/frame_3.cpp -->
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
  std::cout << data.frame(-1) << "\n";
  return 0;
}
```

Output

```text
===================================
     | order_id  customer_id  total
-----------------------------------
0    | 10        1            25   
1    | 11        1            40   
2    | 12        2            15   
3    | 13        2            30   
-----------------------------------
[4 cs x 3 feat]
```
<!-- /example -->

### Example 4

The result is an ordinary `DataFrame`, so its own methods apply.

<!-- example: bundle/reference/nexus/frame_4.cpp -->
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
  std::cout << data.frame("orders").nfeatures() << "\n";
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 5

An error: a name that is not there.

<!-- example: bundle/reference/nexus/frame_5.cpp -->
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
    std::cout << data.frame("items") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "frame: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
frame: Nexus::frame: unknown key 'items'
```
<!-- /example -->

### Example 6

An error: a position outside the nexus.

<!-- example: bundle/reference/nexus/frame_6.cpp -->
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
    std::cout << data.frame(5) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "frame: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
frame: Nexus: table index out of bounds. A position counts from 0 up to the length minus 1; size() gives the length.
```
<!-- /example -->

### Example 7

An error: a nexus without a value cannot be used.

<!-- example: bundle/reference/nexus/frame_7.cpp -->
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
    std::cout << data.frame("orders") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "frame: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
frame: Nexus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`get`](get.md): the same lookup that returns nothing instead of raising
- [`dloc`](dloc.md): the position form under another name
- [`frames`](frames.md): every table

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="flow.html">
    <span class="label">Previous</span>
    <span class="title">flow</span>
  </a>
  <a class="next-link" href="frames.html">
    <span class="label">Next</span>
    <span class="title">frames</span>
  </a>
</div>

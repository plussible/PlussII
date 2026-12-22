<!-- pluss-hand-authored -->

# Locus::summary

[Back to Locus API Reference](../../locus_api_reference)

## Signature

```cpp
pluss::table::DataFrame pluss::bundle::Locus::summary() const
```

## What It Does

Gives one line for each table: its name, how many cases it has and how many features. It is the quickest look at what a workspace holds; [`profile`](profile.md) goes further. The tables are read as aligned tables: a ragged catalog is padded under the workspace policy first (see [`policy`](policy.md)).

## Parameters

None.

## Returns

A `DataFrame` with the features `table`, `ncases` and `nfeatures`, one case for each table in the order of the workspace.

## Errors

Raises `pluss::Error` when the workspace was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Three tables.

<!-- example: bundle/reference/locus/summary_1.cpp -->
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
  std::cout << data.summary() << "\n";
  return 0;
}
```

Output

```text
===================================
     | table      ncases  nfeatures
-----------------------------------
0    | customers  3       3        
1    | orders     4       3        
2    | cities     3       2        
-----------------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 2

The order is the order of the workspace.

<!-- example: bundle/reference/locus/summary_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"orders", Catalog({{"order_id", Stream(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Stream(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Stream(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
      {"customers", Catalog({{"customer_id", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Stream(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
  });
  std::cout << data.summary() << "\n";
  return 0;
}
```

Output

```text
===================================
     | table      ncases  nfeatures
-----------------------------------
0    | orders     4       3        
1    | customers  3       3        
-----------------------------------
[2 cs x 3 feat]
```
<!-- /example -->

### Example 3

Read the counts.

<!-- example: bundle/reference/locus/summary_3.cpp -->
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
  std::cout << data.summary().features({"ncases"}) << "\n";
  return 0;
}
```

Output

```text
=============
     | ncases
-------------
0    | 3     
1    | 4     
-------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 4

A workspace with no tables gives no lines.

<!-- example: bundle/reference/locus/summary_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;

int main() {
  const auto data = Locus(std::vector<std::pair<std::string, Catalog>>{});
  std::cout << data.summary().ncases() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 5

An error: a workspace without a value cannot be used.

<!-- example: bundle/reference/locus/summary_5.cpp -->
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
    std::cout << data.summary() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "summary: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
summary: Locus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`profile`](profile.md): more about each table
- [`scan`](scan.md): the tables and the relationships together

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="stores.html">
    <span class="label">Previous</span>
    <span class="title">stores</span>
  </a>
  <a class="next-link" href="table_meta.html">
    <span class="label">Next</span>
    <span class="title">table_meta</span>
  </a>
</div>

<!-- pluss-hand-authored -->

# Locus::query

[Back to Locus API Reference](../../locus_api_reference)

## Signature

```cpp
pluss::bundle::LocusQuery pluss::bundle::Locus::query() const
pluss::bundle::LocusQuery pluss::bundle::Locus::query(pluss::table::DataFrame::SqlOptions options) const
```

## What It Does

Starts SQL over the workspace: a `LocusQuery` in which every table can be named in the statement. The tables are read as aligned tables under the workspace [`policy`](policy.md), and the result of `execute` is a `Catalog`. `query()` takes the default SQL options; `query(options)` takes a `DataFrame::SqlOptions`.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | A `DataFrame::SqlOptions`: the parameters of the statement and the limits of the run. |

## Returns

A `LocusQuery`.

## Errors

Raises `pluss::Error` when the workspace was declared without a value, or its value was moved to another variable. A statement that cannot be run is reported by [`execute`](../locus-query/execute.md).

## Practical Examples

### Example 1

Select from one table.

<!-- example: bundle/reference/locus/query_1.cpp -->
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
  std::cout << data.query().execute("select name from customers order by name").maxentries() << "\n";
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 2

Join two tables in the statement.

<!-- example: bundle/reference/locus/query_2.cpp -->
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
  std::cout << data.query().execute("select c.name, sum(o.total) as spent from orders o join customers c on o.customer_id = c.customer_id group by c.name order by c.name") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [c.name, spent]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
c.name                   | Note         | Note             | 2       | [Ada, Ben]                                       
spent                    | Series       | Series[float64]  | 2       | [65, 45]                                         
========================================================================================================================
```
<!-- /example -->

### Example 3

With options.

<!-- example: bundle/reference/locus/query_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;
using pluss::table::DataFrame;

int main() {
  const auto data = Locus({
      {"customers", Catalog({{"customer_id", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"name", Stream(pluss::make_note({"Ada", "Ben", "Cy"}))}, {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi"}))}})},
      {"orders", Catalog({{"order_id", Stream(pluss::make_series({10.0, 11.0, 12.0, 13.0}))}, {"customer_id", Stream(pluss::make_series({1.0, 1.0, 2.0, 2.0}))}, {"total", Stream(pluss::make_series({25.0, 40.0, 15.0, 30.0}))}})},
  });
  pluss::table::DataFrame::SqlOptions options;
  std::cout << data.query(options).execute("select count(*) as n from orders").maxentries() << "\n";
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 4

An error: a workspace without a value cannot be used.

<!-- example: bundle/reference/locus/query_4.cpp -->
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
    std::cout << data.query().execute("select 1") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "query: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
query: Locus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`pull`](pull.md): gather streams without SQL
- [`policy`](policy.md): how ragged catalogs are aligned for the statement

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="pull.html">
    <span class="label">Previous</span>
    <span class="title">pull</span>
  </a>
  <a class="next-link" href="read.html">
    <span class="label">Next</span>
    <span class="title">read</span>
  </a>
</div>

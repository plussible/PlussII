<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 924ebbf2b201 -->

# Catalog::sql

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
CatalogSqlAccessor pluss::kindle::Catalog::sql() const
CatalogSqlAccessor pluss::kindle::Catalog::sql(CatalogSqlOptions options) const
```

## What It Does

Starts a query in SQL on the catalog. The catalog is the table `df`; `execute` runs a statement and gives a catalog, `prepare` keeps a statement to run again.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | `sql` (everything DataFrame's SQL takes), `sources` (further named catalogs), `frames` (named tables), `tabelize` (how a ragged catalog becomes one table; default `Strict`) and `ragged` (a policy used instead). |

## Returns

A `CatalogSqlAccessor`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

A query on the catalog; the table is called `df`.

<!-- example: kindle/reference/catalog/sql_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 2.0, 4.0, 8.0}))},
      {"w", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.sql().execute("SELECT v, w FROM df WHERE v > 1 ORDER BY v DESC") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [v, w]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 3       | [8, 4, 2]                                        
w                        | Series       | Series[float64]  | 3       | [40, 30, 20]                                     
========================================================================================================================
```
<!-- /example -->

### Example 2

Group and total.

<!-- example: kindle/reference/catalog/sql_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Tema"}))},
      {"sales", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.sql().execute("SELECT city, SUM(sales) AS total FROM df GROUP BY city ORDER BY city") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [city, total]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 2       | [Accra, Tema]                                    
total                    | Series       | Series[float64]  | 2       | [40, 60]                                         
========================================================================================================================
```
<!-- /example -->

### Example 3

A query prepared once and run later.

<!-- example: kindle/reference/catalog/sql_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 2.0, 4.0, 8.0}))},
      {"w", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto prepared = data.sql().prepare("SELECT COUNT(*) AS n FROM df");
  std::cout << "prepared\n";
  return 0;
}
```

Output

```text
prepared
```
<!-- /example -->

### Example 4

With options: a second catalog available to join.

<!-- example: kindle/reference/catalog/sql_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 2.0, 4.0, 8.0}))},
      {"w", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto extra = Catalog({
      {"v", Stream(pluss::make_series({1.0, 2.0}))},
      {"name", Stream(pluss::make_note({"one", "two"}))},
  });
  pluss::kindle::CatalogSqlOptions options;
  options.sources.emplace_back("extra", &extra);
  std::cout << data.sql(options).execute("SELECT df.v, extra.name FROM df JOIN extra ON df.v = extra.v") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [df.v, extra.name]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
df.v                     | Series       | Series[float64]  | 2       | [1, 2]                                           
extra.name               | Note         | Note             | 2       | [one, two]                                       
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a table that does not exist.

<!-- example: kindle/reference/catalog/sql_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 2.0, 4.0, 8.0}))},
      {"w", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  try {
    std::cout << data.sql().execute("SELECT v FROM nope") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sql: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sql: Catalog::sql().execute: the statement could not be prepared: no such table: nope
```
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/sql_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.sql().execute("SELECT 1") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sql: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sql: Catalog::sql: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`join`](join.md): combine catalogs without SQL
- [`group`](group.md): grouping without SQL

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="split.html">
    <span class="label">Previous</span>
    <span class="title">split</span>
  </a>
  <a class="next-link" href="stack.html">
    <span class="label">Next</span>
    <span class="title">stack</span>
  </a>
</div>

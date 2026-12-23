<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 36615c6a9f4e -->

# DataFrameSqlAccessor::execute

[Back to DataFrameSqlAccessor API Reference](../../dataframe_sql_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameSqlAccessor::execute(std::string_view statement) const
```

## What It Does

Runs one SQL statement against the frame and returns the result as a new `DataFrame`. The frame is exposed to
the statement as the table `df`, and the statement runs in a fresh in-memory SQLite workspace each time, so
nothing is kept between calls.

- Use `execute` for a statement you run once. When the same statement shape runs many times with different
  values, [`prepare`](prepare.md) keeps the call site small.
- [`DataFrame::sql`](../dataframe/sql.md) takes `SqlOptions` for extra joinable sources, default parameters and
  limits.

## Parameters

**statement** (`std::string_view`)

The SQL text. Refer to the frame as `df`. The statement may not contain `{name}` placeholders. Use
[`prepare`](prepare.md) for those.

## Returns

`DataFrame`
    The rows the statement produced, with the column names the statement gave them.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Filter rows and choose columns.

<!-- example: table/reference/dataframe_sql/execute_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });

  std::cout << orders.sql().execute("SELECT id, sales FROM df WHERE sales > 95");
  return 0;
}
```

Output

```text
==================
     | id    sales
------------------
0    | 1     100  
1    | 2     120  
------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 2

Aggregate.

<!-- example: table/reference/dataframe_sql/execute_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  std::cout << orders.sql().execute("SELECT COUNT(*) AS n, SUM(sales) AS total FROM df");
  return 0;
}
```

Output

```text
==================
     | n     total
------------------
0    | 3     310  
------------------
[1 cs x 2 feat]
```
<!-- /example -->

### Example 3

Sort.

<!-- example: table/reference/dataframe_sql/execute_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  std::cout << orders.sql().execute("SELECT city, sales FROM df ORDER BY sales DESC");
  return 0;
}
```

Output

```text
====================
     | city    sales
--------------------
0    | Tema    120  
1    | Accra   100  
2    | Kumasi  90   
--------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 4

A statement that names a column that does not exist throws.

<!-- example: table/reference/dataframe_sql/execute_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  try {
    auto out = orders.sql().execute("SELECT nope FROM df");
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::sql().execute: the statement could not be prepared: no such column: nope
```
<!-- /example -->

### Example 5

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_sql/execute_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  DataFrame bad;
  try {
    std::cout << bad.sql().execute("SELECT id, sales FROM df WHERE sales > 95");
  } catch (const pluss::Error& e) {
    std::cout << "execute: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
execute: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::sql`](../dataframe/sql.md): enters the accessor.
- [`DataFrameSqlAccessor::prepare`](prepare.md): a reusable statement with `{name}` placeholders.

<div class="pluss-inline-prev-next">
  <a class="next-link" href="prepare.html">
    <span class="label">Next</span>
    <span class="title">prepare</span>
  </a>
</div>


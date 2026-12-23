<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: aa35980675dd -->

# Registry::sql

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
RegistrySqlAccessor pluss::scribble::Registry::sql() const
RegistrySqlAccessor pluss::scribble::Registry::sql(RegistrySqlOptions options) const
```

## What It Does

Starts a query in SQL on the registry. The registry is the table `df`; `execute` runs a statement and gives a registry, `prepare` keeps a statement to run again.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | `sql` (everything DataFrame's SQL takes), `sources` (further named registries), `ragged` (how a registry becomes one table) and `kinds` (how a track of mixed kinds is read). |

## Returns

A `RegistrySqlAccessor`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

A query on the registry; the table is called `df`.

<!-- example: scribble/reference/registry/sql_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 2.0, 4.0, 8.0}))},
      {"w", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.sql().execute("SELECT v, w FROM df WHERE v > 1 ORDER BY v DESC") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
v     | Series | 3      | [8, 4, 2]
w     | Series | 3      | [40, 30, 20]
========================================================================================================================
```
<!-- /example -->

### Example 2

Group and total.

<!-- example: scribble/reference/registry/sql_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Accra", "Tema"}))},
      {"sales", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.sql().execute("SELECT city, SUM(sales) AS total FROM df GROUP BY city ORDER BY city") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note   | 2      | [Accra, Tema]
total | Series | 2      | [40, 60]
========================================================================================================================
```
<!-- /example -->

### Example 3

A query prepared once and run later.

<!-- example: scribble/reference/registry/sql_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 2.0, 4.0, 8.0}))},
      {"w", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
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

With options: a second registry available to join.

<!-- example: scribble/reference/registry/sql_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 2.0, 4.0, 8.0}))},
      {"w", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto extra = Registry({
      {"v", Slot(pluss::make_series({1.0, 2.0}))},
      {"name", Slot(pluss::make_note({"one", "two"}))},
  });
  pluss::scribble::RegistrySqlOptions options;
  options.sources.emplace_back("extra", &extra);
  std::cout << data.sql(options).execute("SELECT df.v, extra.name FROM df JOIN extra ON df.v = extra.v") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track      | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
df.v       | Series | 2      | [1, 2]
extra.name | Note   | 2      | [one, two]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a table that does not exist.

<!-- example: scribble/reference/registry/sql_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 2.0, 4.0, 8.0}))},
      {"w", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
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
sql: Registry::sql().execute: the statement could not be prepared: no such table: nope
```
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/sql_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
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
sql: Registry::sql: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`join`](join.md): combine registries without SQL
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

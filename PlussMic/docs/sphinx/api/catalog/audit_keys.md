<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 70d4f0cd0e15 -->

# Catalog::audit_keys

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
CatalogKeyAudit pluss::kindle::Catalog::audit_keys(const pluss::kindle::Catalog& other, const std::vector<std::string>& left_keys, const std::vector<std::string>& right_keys, const pluss::mic::Policy::Ragged& ragged = pluss::mic::Policy::Ragged::defaults(OpClass::Relational)) const
```

## What It Does

Checks a pair of key sets before a join: how many records each side has, whether the keys are unique, how many are missing and how many have no partner.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The other catalog. |
| `left_keys, right_keys` | The keys compared, in the same order. |
| `ragged` | How keys of different lengths are treated; the relational defaults. |

### Audit fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `left_records, right_records` | ``std::int64_t`` | `0` | The number of records on each side. |
| `left_unique, right_unique` | ``bool`` | `false` | Whether each side has every key value once. |
| `left_unkeyed, right_unkeyed` | ``std::int64_t`` | `0` | Records whose key is missing. |
| `left_orphans, right_orphans` | ``std::int64_t`` | `0` | Records with no partner on the other side; unkeyed records count. |

## Returns

A `CatalogKeyAudit`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Count records, uniqueness and orphans before joining.

<!-- example: kindle/reference/catalog/audit_keys_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Catalog({
      {"id", Stream(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Stream(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  const auto audit = people.audit_keys(scores, {"id"}, {"id"});
  std::cout << audit.left_records << " " << audit.right_records << "\n" << audit.left_unique << " " << audit.right_unique << "\n" << audit.left_orphans << " " << audit.right_orphans << "\n";
  return 0;
}
```

Output

```text
4 3
1 1
2 1
```
<!-- /example -->

### Example 2

Repeated key values: not unique.

<!-- example: kindle/reference/catalog/audit_keys_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 1.0, 2.0}))},
      {"city", Stream(pluss::make_note({"a", "b", "c"}))},
  });
  const auto scores = Catalog({
      {"id", Stream(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Stream(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  const auto audit = people.audit_keys(scores, {"id"}, {"id"});
  std::cout << audit.left_unique << " " << audit.right_unique << "\n";
  return 0;
}
```

Output

```text
0 1
```
<!-- /example -->

### Example 3

Missing keys are counted as unkeyed.

<!-- example: kindle/reference/catalog/audit_keys_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}))},
  });
  const auto scores = Catalog({
      {"id", Stream(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Stream(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  const auto audit = people.audit_keys(scores, {"id"}, {"id"});
  std::cout << audit.left_unkeyed << " " << audit.left_orphans << "\n";
  return 0;
}
```

Output

```text
1 2
```
<!-- /example -->

### Example 4

An error: a key must exist.

<!-- example: kindle/reference/catalog/audit_keys_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Catalog({
      {"id", Stream(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Stream(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  try {
    const auto audit = people.audit_keys(scores, {"height"}, {"id"});
    std::cout << audit.left_records << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "audit_keys: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
audit_keys: Catalog::audit_keys: left catalog has no key 'height'
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/audit_keys_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Catalog({
      {"id", Stream(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Stream(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  Catalog none;
  try {
    const auto audit = none.audit_keys(none, {"id"}, {"id"});
    std::cout << audit.left_records << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "audit_keys: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
audit_keys: Catalog::audit_keys: undefined catalog. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`join`](join.md): do the join
- [`join_detailed`](join_detailed.md): the same counts after the join

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="astype.html">
    <span class="label">Previous</span>
    <span class="title">astype</span>
  </a>
  <a class="next-link" href="begin.html">
    <span class="label">Next</span>
    <span class="title">begin</span>
  </a>
</div>

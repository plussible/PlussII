<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7cd4361938d6 -->

# Registry::audit_keys

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::kindle::CatalogKeyAudit pluss::scribble::Registry::audit_keys(const pluss::scribble::Registry& other, const std::vector<std::string>& left_keys, const std::vector<std::string>& right_keys, const pluss::mic::Policy::Ragged& ragged = pluss::mic::Policy::Ragged::defaults(pluss::mic::Policy::Operation::Relational)) const
```

## What It Does

Checks a pair of track sets before a join: how many records each side has, whether the tracks are unique, how many are missing and how many have no partner.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The other registry. |
| `left_keys, right_keys` | The tracks compared, in the same order. |
| `ragged` | How tracks of different lengths are treated; the relational defaults. |

### Audit tracks

| Track | Type | Default | Effect and when to change it |
|---|---|---|---|
| `left_records, right_records` | ``std::int64_t`` | `0` | The number of records on each side. |
| `left_unique, right_unique` | ``bool`` | `false` | Whether each side has every track value once. |
| `left_unkeyed, right_unkeyed` | ``std::int64_t`` | `0` | Records whose track is missing. |
| `left_orphans, right_orphans` | ``std::int64_t`` | `0` | Records with no partner on the other side; unfielded records count. |

## Returns

A `RegistryKeyAudit`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Count records, uniqueness and orphans before joining.

<!-- example: scribble/reference/registry/audit_keys_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Registry({
      {"id", Slot(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Slot(pluss::make_series({20.0, 30.0, 50.0}))},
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

Repeated track values: not unique.

<!-- example: scribble/reference/registry/audit_keys_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 1.0, 2.0}))},
      {"city", Slot(pluss::make_note({"a", "b", "c"}))},
  });
  const auto scores = Registry({
      {"id", Slot(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Slot(pluss::make_series({20.0, 30.0, 50.0}))},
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

Missing tracks are counted as unfielded.

<!-- example: scribble/reference/registry/audit_keys_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}))},
  });
  const auto scores = Registry({
      {"id", Slot(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Slot(pluss::make_series({20.0, 30.0, 50.0}))},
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

An error: a track must exist.

<!-- example: scribble/reference/registry/audit_keys_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Registry({
      {"id", Slot(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Slot(pluss::make_series({20.0, 30.0, 50.0}))},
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
audit_keys: Registry::audit_keys: left registry has no track 'height'
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/audit_keys_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Registry({
      {"id", Slot(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Slot(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  Registry none;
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
audit_keys: Registry::audit_keys: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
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

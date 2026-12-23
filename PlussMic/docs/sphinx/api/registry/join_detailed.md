<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: bd4e9de77da8 -->

# Registry::join_detailed

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
JoinResult pluss::scribble::Registry::join_detailed(const pluss::scribble::Registry& other, const pluss::kindle::CatalogJoinSpec& spec, const pluss::kindle::CatalogJoinOptions& options = {}) const
```

## What It Does

Does the same join as `join` and also reports what happened to the records of both sides: how many were matched, how many had no partner and how many were left out.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The right-hand registry. |
| `spec` | As for `join`: the tracks, `how`, the contract and the suffix. |
| `options` | As for `join`. |

### Result tracks

| Track | Type | Default | Effect and when to change it |
|---|---|---|---|
| `registry` | ``Registry`` | `` | The joined registry, as `join` would give it. |
| `report.output_records` | ``std::int64_t`` | `0` | The number of states in the result. |
| `report.trimmed_left` | ``std::int64_t`` | `0` | Left states cut because the ragged policy kept fewer of them. |
| `report.trimmed_right` | ``std::int64_t`` | `0` | Right states cut for the same reason. |
| `report.summary()` | ``std::string`` | `` | The counts as one sentence: output states, matched pairs, and for each side the states without a partner and the states omitted. |

## Returns

A `RegistryJoinResult`: the joined registry and a report.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The result and a report of what the join did.

<!-- example: scribble/reference/registry/join_detailed_1.cpp -->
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
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  const auto result = people.join_detailed(scores, spec);
  std::cout << result.registry << "\n" << result.report.summary() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id    | Series | 2      | [2, 3]
city  | Note   | 2      | [Tema, Ho]
score | Series | 2      | [20, 30]
========================================================================================================================

2 output record(s); 2 matched pair(s). left: 2 of 4 record(s) without a partner (0 without a key), 2 omitted. right: 1 of 3 without a partner (0 without a key), 1 omitted.
```
<!-- /example -->

### Example 2

The counts as numbers.

<!-- example: scribble/reference/registry/join_detailed_2.cpp -->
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
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  const auto result = people.join_detailed(scores, spec);
  std::cout << result.report.output_records << " " << result.report.trimmed_left << " " << result.report.trimmed_right << "\n";
  return 0;
}
```

Output

```text
2 0 0
```
<!-- /example -->

### Example 3

A `Left` join: nothing is omitted.

<!-- example: scribble/reference/registry/join_detailed_3.cpp -->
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
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  spec.how = pluss::relational::JoinHow::Left;
  const auto result = people.join_detailed(scores, spec);
  std::cout << result.report.summary() << "\n";
  return 0;
}
```

Output

```text
4 output record(s); 2 matched pair(s). left: 2 of 4 record(s) without a partner (0 without a key), 0 omitted. right: 1 of 3 without a partner (0 without a key), 1 omitted.
```
<!-- /example -->

### Example 4

An error: a track must exist.

<!-- example: scribble/reference/registry/join_detailed_4.cpp -->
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
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"height"};
  spec.right_keys = {"id"};
  try {
    const auto result = people.join_detailed(scores, spec);
    std::cout << result.report.summary() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "join_detailed: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
join_detailed: Registry::join_detailed: left registry has no track 'height'
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/join_detailed_5.cpp -->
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
    const auto result = none.join_detailed(none, pluss::kindle::CatalogJoinSpec{});
    std::cout << result.report.summary() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "join_detailed: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
join_detailed: Registry::join_detailed: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`join`](join.md): the registry alone
- [`audit_keys`](audit_keys.md): count orphans before joining

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="join.html">
    <span class="label">Previous</span>
    <span class="title">join</span>
  </a>
  <a class="next-link" href="keywords.html">
    <span class="label">Next</span>
    <span class="title">keywords</span>
  </a>
</div>

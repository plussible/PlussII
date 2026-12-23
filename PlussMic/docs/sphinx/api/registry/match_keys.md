<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 93271bda41d8 -->

# Registry::match_keys

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::kindle::CatalogMatch pluss::scribble::Registry::match_keys(const pluss::scribble::Registry& other, const std::vector<std::string>& left_keys, const std::vector<std::string>& right_keys, pluss::relational::JoinHow how, std::optional<pluss::relational::RelationshipCardinality> validate = std::nullopt, const pluss::mic::Policy::Ragged& ragged = pluss::mic::Policy::Ragged::defaults(pluss::mic::Policy::Operation::Relational)) const
```

## What It Does

Finds which state of each registry pairs with which, on tracks, without building the joined registry. `join` uses it; call it when you want the pairs themselves.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The right-hand registry. |
| `left_keys, right_keys` | The tracks that are compared, in the same order. |
| `how` | Which pairs are made, as for `join`. |
| `validate` | A contract the tracks must meet; none by default. |
| `ragged` | How tracks of different lengths are treated; the relational defaults. |

## Returns

A `RegistryMatch`: `pairs` (the matched state positions of both sides) and the layouts of both registries.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The matching states as positions on each side, for an inner match on a track.

<!-- example: scribble/reference/registry/match_keys_1.cpp -->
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
  const auto matched = people.match_keys(scores, {"id"}, {"id"}, pluss::relational::JoinHow::Inner);
  std::cout << matched.pairs.left.size() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 2

A left match: every left state has a pair, even without a partner.

<!-- example: scribble/reference/registry/match_keys_2.cpp -->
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
  const auto matched = people.match_keys(scores, {"id"}, {"id"}, pluss::relational::JoinHow::Left);
  std::cout << matched.pairs.left.size() << "\n";
  return 0;
}
```

Output

```text
4
```
<!-- /example -->

### Example 3

A contract: met here.

<!-- example: scribble/reference/registry/match_keys_3.cpp -->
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
  const auto matched = people.match_keys(scores, {"id"}, {"id"}, pluss::relational::JoinHow::Inner, pluss::relational::RelationshipCardinality::OneToOne);
  std::cout << matched.pairs.left.size() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 4

An error: a track must exist.

<!-- example: scribble/reference/registry/match_keys_4.cpp -->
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
    const auto matched = people.match_keys(scores, {"height"}, {"id"}, pluss::relational::JoinHow::Inner);
    std::cout << matched.pairs.left.size() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "match_keys: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
match_keys: Registry::match_keys: left registry has no track 'height'
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/match_keys_5.cpp -->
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
    const auto matched = none.match_keys(none, {"id"}, {"id"}, pluss::relational::JoinHow::Inner);
    std::cout << matched.pairs.left.size() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "match_keys: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
match_keys: Registry::match_keys: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`join`](join.md): build the joined registry
- [`audit_keys`](audit_keys.md): count orphans

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="match.html">
    <span class="label">Previous</span>
    <span class="title">match</span>
  </a>
  <a class="next-link" href="matmul.html">
    <span class="label">Next</span>
    <span class="title">matmul</span>
  </a>
</div>

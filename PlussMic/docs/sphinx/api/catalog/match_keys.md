<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: edde3cda99c8 -->

# Catalog::match_keys

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
CatalogMatch pluss::kindle::Catalog::match_keys(const pluss::kindle::Catalog& other, const std::vector<std::string>& left_keys, const std::vector<std::string>& right_keys, relational::JoinHow how, std::optional<relational::RelationshipCardinality> validate = std::nullopt, const pluss::mic::Policy::Ragged& ragged = pluss::mic::Policy::Ragged::defaults(OpClass::Relational)) const
```

## What It Does

Finds which row of each catalog pairs with which, on keys, without building the joined catalog. `join` uses it; call it when you want the pairs themselves.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The right-hand catalog. |
| `left_keys, right_keys` | The keys that are compared, in the same order. |
| `how` | Which pairs are made, as for `join`. |
| `validate` | A contract the keys must meet; none by default. |
| `ragged` | How keys of different lengths are treated; the relational defaults. |

## Returns

A `CatalogMatch`: `pairs` (the matched row positions of both sides) and the layouts of both catalogs.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The matching rows as positions on each side, for an inner match on a key.

<!-- example: kindle/reference/catalog/match_keys_1.cpp -->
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

A left match: every left row has a pair, even without a partner.

<!-- example: kindle/reference/catalog/match_keys_2.cpp -->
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

<!-- example: kindle/reference/catalog/match_keys_3.cpp -->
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

An error: a key must exist.

<!-- example: kindle/reference/catalog/match_keys_4.cpp -->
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
match_keys: Catalog::match_keys: left catalog has no key 'height'
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/match_keys_5.cpp -->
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
match_keys: Catalog::match_keys: undefined catalog. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`join`](join.md): build the joined catalog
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

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c063bf0f13e6 -->

# Catalog::join_detailed

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
CatalogJoinResult pluss::kindle::Catalog::join_detailed(const pluss::kindle::Catalog& other, const CatalogJoinSpec& spec, const CatalogJoinOptions& options = {}) const
```

## What It Does

Does the same join as `join` and also reports what happened to the records of both sides: how many were matched, how many had no partner and how many were left out.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The right-hand catalog. |
| `spec` | As for `join`: the keys, `how`, the contract and the suffix. |
| `options` | As for `join`. |

### Result fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `catalog` | ``Catalog`` | `` | The joined catalog, as `join` would give it. |
| `report.output_records` | ``std::int64_t`` | `0` | The number of rows in the result. |
| `report.trimmed_left` | ``std::int64_t`` | `0` | Left entries cut because the ragged policy kept fewer of them. |
| `report.trimmed_right` | ``std::int64_t`` | `0` | Right entries cut for the same reason. |
| `report.summary()` | ``std::string`` | `` | The counts as one sentence: output rows, matched pairs, and for each side the rows without a partner and the rows omitted. |

## Returns

A `CatalogJoinResult`: the joined catalog and a report.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The result and a report of what the join did.

<!-- example: kindle/reference/catalog/join_detailed_1.cpp -->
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
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  const auto result = people.join_detailed(scores, spec);
  std::cout << result.catalog << "\n" << result.report.summary() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [id, city, score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 2       | [2, 3]                                           
city                     | Note         | Note             | 2       | [Tema, Ho]                                       
score                    | Series       | Series[float64]  | 2       | [20, 30]                                         
========================================================================================================================

2 output record(s); 2 matched pair(s). left: 2 of 4 record(s) without a partner (0 without a key), 2 omitted. right: 1 of 3 without a partner (0 without a key), 1 omitted.
```
<!-- /example -->

### Example 2

The counts as numbers.

<!-- example: kindle/reference/catalog/join_detailed_2.cpp -->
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

<!-- example: kindle/reference/catalog/join_detailed_3.cpp -->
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

An error: a key must exist.

<!-- example: kindle/reference/catalog/join_detailed_4.cpp -->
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
join_detailed: Catalog::join_detailed: left catalog has no key 'height'
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/join_detailed_5.cpp -->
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
join_detailed: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`join`](join.md): the catalog alone
- [`audit_keys`](audit_keys.md): count orphans before joining

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="join.html">
    <span class="label">Previous</span>
    <span class="title">join</span>
  </a>
  <a class="next-link" href="keyaxis.html">
    <span class="label">Next</span>
    <span class="title">keyaxis</span>
  </a>
</div>

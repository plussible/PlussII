<!-- pluss-hand-authored -->

# Locus::policy

[Back to Locus API Reference](../../locus_api_reference)

## Signature

```cpp
const pluss::kindle::TabelizePolicy& pluss::bundle::Locus::policy() const
```

## What It Does

Tells how the catalogs of the workspace are aligned whenever a call needs one rectangular table: the reports ([`summary`](summary.md), [`profile`](profile.md), [`scan`](scan.md), [`schema`](schema.md)), [`nexus`](nexus.md) and the SQL of [`query`](query.md). A new workspace starts with [`default_policy`](default_policy.md); [`with_policy`](with_policy.md) changes it.

## Parameters

None.

### TabelizePolicy

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `align` | ``Align`` | ``Outer`` | `Strict` refuses catalogs whose streams differ in length; `Inner` keeps the shortest length; `Outer` pads to the longest; `Left` and `Right` align to the first or last stream. Change it for ragged data. |
| `align_by` | ``AlignBy`` | ``Label`` | `Label` matches records by their labels where there are labels; `Pos` matches by place. |
| `fill` | ``FillPolicy`` | ``Null`` | What pads an absent record: `Null`, `Scalar` (with `fill_scalar` or `fills`), `ForwardFill`, `BackwardFill` or `Interpolate`. |
| `fill_scalar` | ``std::optional<FillValue>`` | `none` | The value that pads every stream under `FillPolicy::Scalar`. |
| `fills` | ``std::unordered_map<std::string, FillValue>`` | `empty` | A padding value per stream; takes precedence over `fill_scalar` for that stream. |
| `dtype` | ``DTypePolicy`` | ``BestEffort`` | How the type of a padded stream is chosen. |
| `collision` | ``CollisionPolicy`` | ``Error`` | What happens when two records carry the same label. |
| `anchor` | ``std::optional<std::string>`` | `none` | The stream whose labels the others align to. |
| `include_label_feature` | ``bool`` | `false` | True adds the record label as a feature named by `label_feature`. |
| `label_feature` | ``std::string`` | ``"label"`` | The name of that added feature. |

## Returns

A `const TabelizePolicy&`.

## Errors

Raises `pluss::Error` when the workspace was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The policy a new workspace starts with.

<!-- example: bundle/reference/locus/policy_1.cpp -->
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
  const auto& policy = data.policy();
  std::cout << std::boolalpha << (policy.align == pluss::kindle::Align::Outer) << "\n";
  std::cout << std::boolalpha << (policy.fill == pluss::kindle::FillPolicy::Null) << "\n";
  std::cout << std::boolalpha << (policy.align_by == pluss::kindle::AlignBy::Label) << "\n";
  return 0;
}
```

Output

```text
true
true
true
```
<!-- /example -->

### Example 2

The policy decides how a ragged catalog is padded.

<!-- example: bundle/reference/locus/policy_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"left", Catalog({{"a", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"b", Stream(pluss::make_series({4.0, 5.0}))}})},
      {"right", Catalog({{"c", Stream(pluss::make_series({7.0, 8.0, 9.0, 10.0}))}})},
  });
  std::cout << data.nexus().frame("left").ncases() << "\n";
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 3

After `with_policy` the new workspace carries the new policy.

<!-- example: bundle/reference/locus/policy_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Locus({
      {"left", Catalog({{"a", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"b", Stream(pluss::make_series({4.0, 5.0}))}})},
      {"right", Catalog({{"c", Stream(pluss::make_series({7.0, 8.0, 9.0, 10.0}))}})},
  });
  pluss::kindle::TabelizePolicy policy;
  policy.align = pluss::kindle::Align::Inner;
  const auto trimmed = data.with_policy(policy);
  std::cout << std::boolalpha << (trimmed.policy().align == pluss::kindle::Align::Inner) << "\n";
  std::cout << trimmed.nexus().frame("left").ncases() << "\n";
  return 0;
}
```

Output

```text
true
2
```
<!-- /example -->

### Example 4

A workspace with no tables has the default too.

<!-- example: bundle/reference/locus/policy_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;

int main() {
  const auto data = Locus(std::vector<std::pair<std::string, Catalog>>{});
  std::cout << std::boolalpha << (data.policy().align == pluss::kindle::Align::Outer) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 5

An error: a workspace without a value cannot be used.

<!-- example: bundle/reference/locus/policy_5.cpp -->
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
    std::cout << std::boolalpha << (data.policy().align == pluss::kindle::Align::Outer) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "policy: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
policy: Locus: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`with_policy`](with_policy.md): set another policy
- [`default_policy`](default_policy.md): the policy a new workspace starts with
- [`nexus`](nexus.md): the aligned workspace the policy builds

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="plan.html">
    <span class="label">Previous</span>
    <span class="title">plan</span>
  </a>
  <a class="next-link" href="profile.html">
    <span class="label">Next</span>
    <span class="title">profile</span>
  </a>
</div>

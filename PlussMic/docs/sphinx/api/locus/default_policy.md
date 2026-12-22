<!-- pluss-hand-authored -->

# Locus::default_policy

[Back to Locus API Reference](../../locus_api_reference)

## Signature

```cpp
static pluss::kindle::TabelizePolicy pluss::bundle::Locus::default_policy()
```

## What It Does

Gives the policy a new workspace starts with: `Outer` alignment by label, nulls for padding. It is a static call, so no workspace is needed.

## Parameters

None.

## Returns

A `TabelizePolicy`.

## Errors

Does not raise.

## Practical Examples

### Example 1

The alignment.

<!-- example: bundle/reference/locus/default_policy_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;

int main() {
  const auto policy = Locus::default_policy();
  std::cout << std::boolalpha << (policy.align == pluss::kindle::Align::Outer) << "\n";
  std::cout << std::boolalpha << (policy.align_by == pluss::kindle::AlignBy::Label) << "\n";
  return 0;
}
```

Output

```text
true
true
```
<!-- /example -->

### Example 2

The padding.

<!-- example: bundle/reference/locus/default_policy_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;

int main() {
  const auto policy = Locus::default_policy();
  std::cout << std::boolalpha << (policy.fill == pluss::kindle::FillPolicy::Null) << "\n";
  std::cout << std::boolalpha << (policy.fill_scalar.has_value()) << "\n";
  return 0;
}
```

Output

```text
true
false
```
<!-- /example -->

### Example 3

A new workspace uses it.

<!-- example: bundle/reference/locus/default_policy_3.cpp -->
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
  std::cout << std::boolalpha << (data.policy().align == Locus::default_policy().align) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 4

Start from it and change one field.

<!-- example: bundle/reference/locus/default_policy_4.cpp -->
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
  pluss::kindle::TabelizePolicy policy = Locus::default_policy();
  policy.align = pluss::kindle::Align::Inner;
  std::cout << data.with_policy(policy).nexus().frame("left").ncases() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

## See Also

- [`policy`](policy.md): the policy of a workspace
- [`with_policy`](with_policy.md): set another policy

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="deduce.html">
    <span class="label">Previous</span>
    <span class="title">deduce</span>
  </a>
  <a class="next-link" href="defined.html">
    <span class="label">Next</span>
    <span class="title">defined</span>
  </a>
</div>

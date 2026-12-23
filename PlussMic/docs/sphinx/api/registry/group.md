<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: cb16b63cce1b -->

# Registry::group

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::RegistryGroupBuilder pluss::scribble::Registry::group() const
pluss::scribble::RegistryGroupBuilder pluss::scribble::Registry::group(const pluss::table::DataFrame::GroupOptions& options) const
pluss::scribble::RegistryGroupBuilder pluss::scribble::Registry::group(const pluss::table::DataFrame::GroupOptions& options, const pluss::mic::Policy::Ragged& policy) const
pluss::scribble::RegistryGroupBuilder pluss::scribble::Registry::group(const pluss::table::DataFrame::GroupOptions& options, const pluss::mic::Policy::Ragged& policy, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Starts a grouping. `group()` only binds the registry and the options; `by` names the track to group by and gives a grouped registry on which `sum`, `mean`, `count` and the other group operations run.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | Grouping settings; `dropnull` (default true) leaves out states whose group value is missing. |
| `policy` | How tracks of different lengths line up. |
| `kinds` | How a track of mixed kinds is read. |

## Returns

A `RegistryGroupBuilder`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Group by a track and add up another.

<!-- example: scribble/reference/registry/group_1.cpp -->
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
  std::cout << data.group().by("city").sum("sales") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track     | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city      | Note   | 2      | [Accra, Tema]
sales_sum | Series | 2      | [40, 60]
========================================================================================================================
```
<!-- /example -->

### Example 2

Options for grouping; here missing group values are kept.

<!-- example: scribble/reference/registry/group_2.cpp -->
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
  pluss::table::DataFrame::GroupOptions options;
  options.dropnull = false;
  std::cout << data.group(options).by("city").count() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track       | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city        | Note   | 2      | [Accra, Tema]
sales_count | Series | 2      | [2, 2]
========================================================================================================================
```
<!-- /example -->

### Example 3

Options and a ragged policy.

<!-- example: scribble/reference/registry/group_3.cpp -->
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
  pluss::table::DataFrame::GroupOptions options;
  const auto policy = pluss::mic::Policy::Ragged::defaults(pluss::mic::Policy::Operation::Reduce);
  std::cout << data.group(options, policy).by("city").mean("sales") << "\n";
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
city       | Note   | 2      | [Accra, Tema]
sales_mean | Series | 2      | [20, 30]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/group_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.group().by("a").count() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "group: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
group: Registry::group: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`sort`](sort.md): order the states

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="grep.html">
    <span class="label">Previous</span>
    <span class="title">grep</span>
  </a>
  <a class="next-link" href="gt.html">
    <span class="label">Next</span>
    <span class="title">gt</span>
  </a>
</div>

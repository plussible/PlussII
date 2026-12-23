<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7c8d74882904 -->

# Registry::kinds

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::kinds(const pluss::scribble::Policy::Kinds& policy) const
pluss::scribble::Registry pluss::scribble::Registry::kinds(std::nullopt_t) const
std::optional<pluss::scribble::Policy::Kinds> pluss::scribble::Registry::kinds() const
```

## What It Does

Reads or sets the policy for a track that holds cells of more than one kind. With no policy, an operation on such a track raises; a carried policy is used by every later call unless the call passes its own.

## Parameters

| Parameter | Meaning |
|---|---|
| `policy` | `Strict` (raise), `Only` (read one kind) or `ByKind` (each kind on its own), with `kind`, `order` and `others` as listed on the Slot pages; `std::nullopt` removes it. |

### Policy::Kinds tracks

| Track | Type | Default | Effect and when to change it |
|---|---|---|---|
| `mixed` | `Policy::Mixed` | `Strict` | `Strict` raises on a mixed track; `Only` reads the cells of `kind` and the null cells; `ByKind` orders and compares within each kind. |
| `kind` | `SlotKind` | `Series` | The kind `Only` reads: `Series`, `Note`, `Timeline` or `Duration`. |
| `order` | `std::vector<SlotKind>` | `Series, Timeline, Duration, Note` | The order of the kinds under `ByKind`. |
| `others` | `Policy::Others` | `Natural` | What happens to the cells `Only` leaves out: `Natural` (the method's own rule), `Keep`, `Null` or `Drop`. |

## Returns

The current policy (`std::optional<Policy::Kinds>`), or a new `Registry` that carries the policy given.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

No policy is set by default.

<!-- example: scribble/reference/registry/kinds_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({{"m", Slot::mix({1.5, "two", 3.0})}, {"n", Slot(pluss::make_series({1.0, 2.0, 3.0}))}});
  std::cout << std::boolalpha << data.kinds().has_value() << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 2

Carry a policy that reads only the numbers of a mixed track.

<!-- example: scribble/reference/registry/kinds_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({{"m", Slot::mix({1.5, "two", 3.0})}, {"n", Slot(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto carried = data.kinds(pluss::scribble::Policy::series_only);
  std::cout << carried.sum() << "\n";
  return 0;
}
```

Output

```text
0  4.5
1  6
ptype: Series
```
<!-- /example -->

### Example 3

Without a policy a mixed track raises.

<!-- example: scribble/reference/registry/kinds_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({{"m", Slot::mix({1.5, "two", 3.0})}, {"n", Slot(pluss::make_series({1.0, 2.0, 3.0}))}});
  try {
    std::cout << data.sum() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sum: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sum: Registry::sum: track 'm': holds cells of more than one kind; choose a kinds policy (Registry::kinds(...) or the overload that takes one, e.g. Policy::series_only)
```
<!-- /example -->

### Example 4

Each kind on its own.

<!-- example: scribble/reference/registry/kinds_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({{"m", Slot::mix({1.5, "two", 3.0})}, {"n", Slot(pluss::make_series({1.0, 2.0, 3.0}))}});
  std::cout << data.kinds(pluss::scribble::Policy::by_kind).kinds().has_value() << "\n";
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 5

`std::nullopt` removes the carried policy.

<!-- example: scribble/reference/registry/kinds_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({{"m", Slot::mix({1.5, "two", 3.0})}, {"n", Slot(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto carried = data.kinds(pluss::scribble::Policy::series_only);
  std::cout << carried.kinds(std::nullopt).kinds().has_value() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/kinds_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.kinds().has_value() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "kinds: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
kinds: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ragged`](ragged.md): the policy for tracks of different lengths

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="kindelize.html">
    <span class="label">Previous</span>
    <span class="title">kindelize</span>
  </a>
  <a class="next-link" href="kurtosis.html">
    <span class="label">Next</span>
    <span class="title">kurtosis</span>
  </a>
</div>

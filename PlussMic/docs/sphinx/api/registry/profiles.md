<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c3ae63d3548c -->

# Registry::profiles

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
std::unordered_map<std::string, std::unordered_map<std::string, std::int64_t>> pluss::scribble::Registry::profiles() const
```

## What It Does

Counts, for every track, how many cells of each kind it holds. A track with one entry is of one kind; a track with more is mixed.

## Parameters

None.

## Returns

A map from track name to a map from kind name to count.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The kinds of cells in each track.

<!-- example: scribble/reference/registry/profiles_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({{"m", Slot::mix({1.5, "two", 3.0})}, {"n", Slot(pluss::make_series({1.0, 2.0, 3.0}))}});
  for (const auto& [field, counts] : data.profiles()) {
    for (const auto& [kind, n] : counts) std::cout << field << " " << kind << " " << n << "\n";
  }
  return 0;
}
```

Output

```text
n Series 3
m Note 1
m Series 2
```
<!-- /example -->

### Example 2

A track of one kind has one entry.

<!-- example: scribble/reference/registry/profiles_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  for (const auto& [field, counts] : data.profiles()) std::cout << field << " " << counts.size() << "\n";
  return 0;
}
```

Output

```text
v 1
```
<!-- /example -->

### Example 3

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/profiles_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.profiles().size() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "profiles: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
profiles: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`kinds`](kinds.md): the policy for mixed tracks
- [`ptypes`](ptypes.md): the kind of each track

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="prod.html">
    <span class="label">Previous</span>
    <span class="title">prod</span>
  </a>
  <a class="next-link" href="ptypes.html">
    <span class="label">Next</span>
    <span class="title">ptypes</span>
  </a>
</div>

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ff19b7c9502c -->

# Slot::type_counts

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
std::unordered_map<std::string, std::int64_t> pluss::scribble::Slot::type_counts() const
```

## What It Does

Counts the cells of each kind.

## Parameters

None.

## Returns

A map from kind name to number of cells.

## Errors

Raises `pluss::Error` when the slot was declared without a value.

## Practical Examples

### Example 1

How many cells of each kind.

<!-- example: scribble/reference/slot/type_counts_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, "fig", 2.5});
  std::cout << data.type_counts().at("Series") << "\n";
  std::cout << data.type_counts().at("Note") << "\n";
  return 0;
}
```

Output

```text
2
1
```
<!-- /example -->

### Example 2

An ordinary slot has one entry.

<!-- example: scribble/reference/slot/type_counts_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.type_counts().size() << "\n";
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 3

Missing cells are counted on their own.

<!-- example: scribble/reference/slot/type_counts_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, pluss::series::null});
  for (const auto& [kind, count] : data.type_counts()) std::cout << kind << " " << count << "\n";
  return 0;
}
```

Output

```text
null 1
Series 1
```
<!-- /example -->

### Example 4

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/type_counts_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.type_counts().size() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "type_counts: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
type_counts: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ptype`](ptype.md): the kind as a word
- [`mix`](mix.md): build a mixed slot

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ts.html">
    <span class="label">Previous</span>
    <span class="title">ts</span>
  </a>
  <a class="next-link" href="unique.html">
    <span class="label">Next</span>
    <span class="title">unique</span>
  </a>
</div>

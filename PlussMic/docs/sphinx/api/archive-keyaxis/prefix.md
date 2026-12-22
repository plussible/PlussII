<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2b5f32bf7dc1 -->

# ArchiveKeyAxisAccessor::prefix

[Back to ArchiveKeyAxisAccessor API Reference](../../archive_keyaxis_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::ArchiveKeyAxisAccessor::prefix(std::string_view prefix) const
```

## What It Does

Keeps the keys whose name starts with the text, in every catalog.

## Parameters

| Parameter | Meaning |
|---|---|
| `prefix` | The text a key name must start with. |

## Returns

An `Archive` with the matching keys.

## Errors

Raises `pluss::Error` when the archive was declared without a value.

## Practical Examples

### Example 1

Keys that start with a word.

<!-- example: kindle/reference/archive_keyaxis/prefix_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score_a", Stream(pluss::make_series({1.0, 2.0}))}, {"score_b", Stream(pluss::make_series({3.0, 4.0}))}, {"Visits", Stream(pluss::make_series({5.0, 6.0}))}, {"city", Stream(pluss::make_note({"Accra", "Tema"}))}}),
  });
  std::cout << data.keyaxis().prefix("score") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Archive
------------------------------------------------------------------------------------------------------------------------
fact            | value
------------------------------------------------------------------------------------------------------------------------
depth           | 1 catalogs
keys            | 2 each
entries per key | 2 each
key names       | the same in every catalog
ptypes          | Series × 2
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 2

The comparison is case-sensitive.

<!-- example: kindle/reference/archive_keyaxis/prefix_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score_a", Stream(pluss::make_series({1.0, 2.0}))}, {"score_b", Stream(pluss::make_series({3.0, 4.0}))}, {"Visits", Stream(pluss::make_series({5.0, 6.0}))}, {"city", Stream(pluss::make_note({"Accra", "Tema"}))}}),
  });
  std::cout << data.keyaxis().prefix("visits").catalog(0).nkeys() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 3

A prefix that fits no key keeps none.

<!-- example: kindle/reference/archive_keyaxis/prefix_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score_a", Stream(pluss::make_series({1.0, 2.0}))}, {"score_b", Stream(pluss::make_series({3.0, 4.0}))}, {"Visits", Stream(pluss::make_series({5.0, 6.0}))}, {"city", Stream(pluss::make_note({"Accra", "Tema"}))}}),
  });
  std::cout << data.keyaxis().prefix("zzz").catalog(0).nkeys() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 4

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive_keyaxis/prefix_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.keyaxis().prefix("a") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "prefix: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
prefix: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`like`](like.md): a neighbour
- [`match`](match.md): a neighbour
- [`suffix`](suffix.md): a neighbour
- [`series`](series.md): a neighbour
- [`note`](note.md): a neighbour
- [`timeline`](timeline.md): a neighbour
- [`duration`](duration.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="note.html">
    <span class="label">Previous</span>
    <span class="title">note</span>
  </a>
  <a class="next-link" href="series.html">
    <span class="label">Next</span>
    <span class="title">series</span>
  </a>
</div>

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8b6bd3923a46 -->

# ArchiveKeyAxisAccessor::match

[Back to ArchiveKeyAxisAccessor API Reference](../../archive_keyaxis_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::ArchiveKeyAxisAccessor::match(std::string_view pattern) const
```

## What It Does

Keeps the keys whose whole name matches a regular expression, in every catalog.

## Parameters

| Parameter | Meaning |
|---|---|
| `pattern` | A regular expression the whole key name must match. |

## Returns

An `Archive` with the matching keys.

## Errors

Raises `pluss::Error` when the pattern is not valid, and when the archive was declared without a value.

## Practical Examples

### Example 1

A pattern for the score keys.

<!-- example: kindle/reference/archive_keyaxis/match_1.cpp -->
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
  std::cout << data.keyaxis().match("score_.") << "\n";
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

The whole name must match: a part is not enough.

<!-- example: kindle/reference/archive_keyaxis/match_2.cpp -->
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
  std::cout << data.keyaxis().match("score").catalog(0).nkeys() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 3

Alternatives.

<!-- example: kindle/reference/archive_keyaxis/match_3.cpp -->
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
  std::cout << data.keyaxis().match("city|Visits") << "\n";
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
ptypes          | Note × 1, Series × 1
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a pattern that is not valid.

<!-- example: kindle/reference/archive_keyaxis/match_4.cpp -->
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
  try {
    std::cout << data.keyaxis().match("(") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "match: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
match: Archive::keyaxis().match: invalid regex '(': The expression contained mismatched ( and ).
```
<!-- /example -->

### Example 5

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive_keyaxis/match_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.keyaxis().match("a") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "match: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
match: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`like`](like.md): a neighbour
- [`prefix`](prefix.md): a neighbour
- [`suffix`](suffix.md): a neighbour
- [`series`](series.md): a neighbour
- [`note`](note.md): a neighbour
- [`timeline`](timeline.md): a neighbour
- [`duration`](duration.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="like.html">
    <span class="label">Previous</span>
    <span class="title">like</span>
  </a>
  <a class="next-link" href="note.html">
    <span class="label">Next</span>
    <span class="title">note</span>
  </a>
</div>

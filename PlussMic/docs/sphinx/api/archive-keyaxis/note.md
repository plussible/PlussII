<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 682ff91d4e09 -->

# ArchiveKeyAxisAccessor::note

[Back to ArchiveKeyAxisAccessor API Reference](../../archive_keyaxis_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::ArchiveKeyAxisAccessor::note() const
```

## What It Does

Keeps the keys that hold text, in every catalog.

## Parameters

None.

## Returns

An `Archive` with the text keys only.

## Errors

Raises `pluss::Error` when the archive was declared without a value.

## Practical Examples

### Example 1

Keep the text key.

<!-- example: kindle/reference/archive_keyaxis/note_1.cpp -->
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
  std::cout << data.keyaxis().note() << "\n";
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
keys            | 1 each
entries per key | 2 each
key names       | the same in every catalog
ptypes          | Note × 1
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 2

No text keys: none stay.

<!-- example: kindle/reference/archive_keyaxis/note_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({1.0, 2.0}))}}),
  });
  std::cout << data.keyaxis().note().catalog(0).nkeys() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 3

Several text keys.

<!-- example: kindle/reference/archive_keyaxis/note_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"a", Stream(pluss::make_note({"x"}))}, {"b", Stream(pluss::make_note({"y"}))}, {"c", Stream(pluss::make_series({1.0}))}}),
  });
  std::cout << data.keyaxis().note() << "\n";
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
entries per key | 1 each
key names       | the same in every catalog
ptypes          | Note × 2
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive_keyaxis/note_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.keyaxis().note() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "note: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
note: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`like`](like.md): a neighbour
- [`match`](match.md): a neighbour
- [`prefix`](prefix.md): a neighbour
- [`suffix`](suffix.md): a neighbour
- [`series`](series.md): a neighbour
- [`timeline`](timeline.md): a neighbour
- [`duration`](duration.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="match.html">
    <span class="label">Previous</span>
    <span class="title">match</span>
  </a>
  <a class="next-link" href="prefix.html">
    <span class="label">Next</span>
    <span class="title">prefix</span>
  </a>
</div>

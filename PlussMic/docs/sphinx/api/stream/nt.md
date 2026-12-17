<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c9b690ca6b4c -->

# Stream::nt

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
StreamNoteAccessor pluss::kindle::Stream::nt() const
```

## What It Does

Opens the text accessor: case changes, searching, splitting, padding and replacement, applied to each value.

## Parameters

None.

## Returns

A `pluss::kindle::StreamNoteAccessor`.

## Errors

Raises `pluss::Error` when the values are not text.

## Practical Examples

### Example 1

Change the case.

<!-- example: kindle/reference/stream/nt_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.nt().upper().to_string() << "\n";
  return 0;
}
```

Output

```text
0  FIG
1  APPLE
2  FIG
ptype: Note
```
<!-- /example -->

### Example 2

Lengths and tests.

<!-- example: kindle/reference/stream/nt_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.nt().length().to_string() << "\n";
  std::cout << data.nt().starts("f").to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  5
2  3
ptype: Series
0  true
1  false
2  true
ptype: Series
```
<!-- /example -->

### Example 3

Replace part of each value.

<!-- example: kindle/reference/stream/nt_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.nt().replace("fig", "date").to_string() << "\n";
  return 0;
}
```

Output

```text
0  date
1  apple
2  date
ptype: Note
```
<!-- /example -->

### Example 4

An error: text operations need text.

<!-- example: kindle/reference/stream/nt_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.nt().upper().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nt: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nt: Stream::upper: expected Note payload
```
<!-- /example -->

## See Also

- [`cast`](cast.md): convert to text first
- [`extract`](extract.md): pull out parts

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nrecords.html">
    <span class="label">Previous</span>
    <span class="title">nrecords</span>
  </a>
  <a class="next-link" href="percentiles.html">
    <span class="label">Next</span>
    <span class="title">percentiles</span>
  </a>
</div>

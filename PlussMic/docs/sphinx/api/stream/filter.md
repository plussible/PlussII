<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d5ad18f75c58 -->

# Stream::filter

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::filter(const pluss::Series& bool_mask) const
pluss::kindle::Stream pluss::kindle::Stream::filter(const pluss::table::Shelf& bool_mask) const
```

## What It Does

Keeps the positions whose mask entry is true.

## Parameters

| Parameter | Meaning |
|---|---|
| `bool_mask` | One true or false for each position, as a `pluss::Series` or a `pluss::table::Shelf`. |

## Returns

A new `Stream`. The original is unchanged.

## Errors

Raises `pluss::Error` when the mask length differs from the stream length, and when the stream was declared without a value.

## Practical Examples

### Example 1

A mask written out.

<!-- example: kindle/reference/stream/filter_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto keep = pluss::make_series({true, false, true, false, true});
  std::cout << data.filter(keep).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  4
2  5
ptype: Series
```
<!-- /example -->

### Example 2

The mask may also be a `Shelf` column.

<!-- example: kindle/reference/stream/filter_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto keep = pluss::table::Shelf(pluss::make_series({false, true, true, false, false}));
  std::cout << data.filter(keep).to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  4
ptype: Series
```
<!-- /example -->

### Example 3

A kept position that was missing stays missing.

<!-- example: kindle/reference/stream/filter_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  const auto keep = pluss::make_series({true, true, false, false, true});
  std::cout << data.filter(keep).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  NULL
2  NULL
ptype: Series
```
<!-- /example -->

### Example 4

An error: the mask needs one entry for each position.

<!-- example: kindle/reference/stream/filter_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto keep = pluss::make_series({true, false});
  try {
    std::cout << data.filter(keep).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "filter: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
filter: Stream::filter: bool mask length mismatch
```
<!-- /example -->

## See Also

- [`take`](take.md): chosen positions
- [`put`](put.md): replace values where a mask is true
- [`dropnull`](dropnull.md): remove missing values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillposinf.html">
    <span class="label">Previous</span>
    <span class="title">fillposinf</span>
  </a>
  <a class="next-link" href="fingerprint.html">
    <span class="label">Next</span>
    <span class="title">fingerprint</span>
  </a>
</div>

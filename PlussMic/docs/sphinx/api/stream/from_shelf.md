<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: db14dacd819a -->

# Stream::from_shelf

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
static pluss::kindle::Stream pluss::kindle::Stream::from_shelf(const pluss::table::Shelf& shelf, std::optional<pluss::table::Shelf> cases = std::nullopt)
```

## What It Does

Builds a `Stream` from a `pluss::table::Shelf`, keeping the values, the missing marks and the name.

## Parameters

| Parameter | Meaning |
|---|---|
| `shelf` | The column to take. |
| `cases` | Case labels, one per position. |

## Returns

A new `Stream`.

## Errors

Raises `pluss::Error` when the column was declared without data.

## Practical Examples

### Example 1

From a column of numbers.

<!-- example: kindle/reference/stream/from_shelf_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const pluss::table::Shelf shelf(pluss::make_series({1.0, 2.0}));
  std::cout << Stream::from_shelf(shelf).to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  2
ptype: Series
```
<!-- /example -->

### Example 2

The name and the missing values come across.

<!-- example: kindle/reference/stream/from_shelf_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto shelf = pluss::table::Shelf(pluss::make_series({1.0, 2.0}), pluss::make_series({true, false})).name("price");
  std::cout << Stream::from_shelf(shelf).to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  NULL
Name: price, ptype: Series
```
<!-- /example -->

### Example 3

Text.

<!-- example: kindle/reference/stream/from_shelf_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const pluss::table::Shelf shelf(pluss::make_note({"fig"}));
  std::cout << Stream::from_shelf(shelf).to_string() << "\n";
  return 0;
}
```

Output

```text
0  fig
ptype: Note
```
<!-- /example -->

### Example 4

Labels can be given at the same time.

<!-- example: kindle/reference/stream/from_shelf_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const pluss::table::Shelf shelf(pluss::make_series({1.0}));
  std::cout << Stream::from_shelf(shelf, pluss::table::Shelf(pluss::make_note({"mon"}))).to_string() << "\n";
  return 0;
}
```

Output

```text
mon  1
ptype: Series
```
<!-- /example -->

### Example 5

An error: the column was declared without data.

<!-- example: kindle/reference/stream/from_shelf_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const pluss::table::Shelf shelf;
  try {
    std::cout << Stream::from_shelf(shelf).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "from_shelf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
from_shelf: Stream::from_shelf requires a defined shelf
```
<!-- /example -->

## See Also

- [`tabelize`](tabelize.md): the reverse

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="freq.html">
    <span class="label">Previous</span>
    <span class="title">freq</span>
  </a>
  <a class="next-link" href="gather.html">
    <span class="label">Next</span>
    <span class="title">gather</span>
  </a>
</div>

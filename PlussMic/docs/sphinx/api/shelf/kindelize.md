<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: bb77e2c3fe47 -->

# Shelf::kindelize

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
pluss::kindle::Stream Shelf::kindelize()
```

## What It Does

Turns the shelf into a `pluss::kindle::Stream` holding the same values, so the stream surface can be used on them. The values are copied into the stream; the shelf is unchanged.

## Parameters

`None`

## Returns

`pluss::kindle::Stream`
    A stream with the same values as the shelf.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Call the simplest overload.

<!-- example: table/reference/shelf/kindelize_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto shelf = pluss::table::Shelf(pluss::make_series({10.0, 20.0, 30.0}));

  auto out = shelf.kindelize();
  std::cout << out << "\n";
  return 0;
}
```

Output

```text
0  10
1  20
2  30
ptype: Series
```
<!-- /example -->

### Example 2

A text shelf becomes a stream of text.

<!-- example: table/reference/shelf/kindelize_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto t = Shelf(pluss::make_note({"a", "b", "c"}));
  auto stream = t.kindelize();
  std::cout << stream << "\n";
  return 0;
}
```

Output

```text
0  a
1  b
2  c
ptype: Note
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/kindelize_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto shelf = pluss::table::Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  Shelf bad;
  try {
    auto out = bad.kindelize();
  } catch (const pluss::Error& e) {
    std::cout << "kindelize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
kindelize: Stream::from_shelf requires a defined shelf
```
<!-- /example -->

## See Also



<div class="pluss-inline-prev-next">
  <a class="prev-link" href="kind.html">
    <span class="label">Previous</span>
    <span class="title">kind</span>
  </a>
  <a class="next-link" href="kurtosis.html">
    <span class="label">Next</span>
    <span class="title">kurtosis</span>
  </a>
</div>


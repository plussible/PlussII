<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 00f8fe5cc6f1 -->

# Stream::as_note

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
const pluss::Note& pluss::kindle::Stream::as_note() const
```

## What It Does

Gives the values as a `pluss::Note`. Use it when you know the stream holds that kind; `kind` tells you.

## Parameters

None.

## Returns

A `pluss::Note`, by reference: it is the stored column itself, not a copy.

## Errors

Raises `pluss::Error` when the stream holds another kind or was declared without a value.

## Practical Examples

### Example 1

Take the column out to use it with functions that work on it.

<!-- example: kindle/reference/stream/as_note_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.as_note() << "\n";
  return 0;
}
```

Output

```text
Note(shape=[3], dim=1, numel=3, encoding=utf8)
["fig", "apple", "fig"]
```
<!-- /example -->

### Example 2

A selection gives just those values.

<!-- example: kindle/reference/stream/as_note_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.head(1).as_note() << "\n";
  return 0;
}
```

Output

```text
Note(shape=[1], dim=1, numel=1, encoding=utf8)
["fig"]
```
<!-- /example -->

### Example 3

The column that comes back does not say which values are missing, and what sits at a missing position means nothing; use `notnull` for that.

<!-- example: kindle/reference/stream/as_note_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "pear"}), pluss::make_series({true, false}));
  std::cout << data.as_note() << "\n";
  std::cout << data.notnull().to_string() << "\n";
  return 0;
}
```

Output

```text
Note(shape=[2], dim=1, numel=2, encoding=utf8)
["fig", "pear"]
0  true
1  false
ptype: Series
```
<!-- /example -->

### Example 4

An error: the values are of another kind.

<!-- example: kindle/reference/stream/as_note_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.as_note() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "as_note: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
as_note: Stream payload is not Note
```
<!-- /example -->

### Example 5

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/as_note_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.as_note() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "as_note: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
as_note: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`kind`](kind.md): which kind is held
- [`tabelize`](tabelize.md): the values as a column of any kind

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="as_duration.html">
    <span class="label">Previous</span>
    <span class="title">as_duration</span>
  </a>
  <a class="next-link" href="as_series.html">
    <span class="label">Next</span>
    <span class="title">as_series</span>
  </a>
</div>

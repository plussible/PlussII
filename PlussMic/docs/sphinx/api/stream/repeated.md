<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 58cbd65b3e34 -->

# Stream::repeated

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::repeated() const
```

## What It Does

Marks every position whose value occurs more than once, including its first appearance.

## Parameters

None.

## Returns

A new `Stream` of true and false with the length of the stream.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

All appearances of a repeated value are marked.

<!-- example: kindle/reference/stream/repeated_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  std::cout << data.repeated().to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  false
2  false
3  true
4  false
ptype: Series
```
<!-- /example -->

### Example 2

Numbers behave the same way.

<!-- example: kindle/reference/stream/repeated_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.repeated().to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  false
3  true
4  false
ptype: Series
```
<!-- /example -->

### Example 3

Keep only the values that occur once.

<!-- example: kindle/reference/stream/repeated_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  const auto marks = data.repeated();
  std::cout << data.filter(marks.as_series().logical_not()).to_string() << "\n";
  return 0;
}
```

Output

```text
0  apple
1  pear
2  kiwi
ptype: Note
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/repeated_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.repeated().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "repeated: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
repeated: Stream::repeated: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`duplicated`](duplicated.md): choose which appearance to leave unmarked
- [`freq`](freq.md): counts

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="reduce_groups.html">
    <span class="label">Previous</span>
    <span class="title">reduce_groups</span>
  </a>
  <a class="next-link" href="replace.html">
    <span class="label">Next</span>
    <span class="title">replace</span>
  </a>
</div>

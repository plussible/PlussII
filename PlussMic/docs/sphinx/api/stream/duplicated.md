<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 41a59d655e65 -->

# Stream::duplicated

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::duplicated(bool keep_first = true, bool keep_last = false) const
```

## What It Does

Marks, position by position, the values that repeat.

## Parameters

| Parameter | Meaning |
|---|---|
| `keep_first` | True (the default) leaves the first appearance of a repeated value unmarked. |
| `keep_last` | True leaves the last appearance unmarked (default false). |

## Returns

A new `Stream` of true and false with the length of the stream.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

By default the first appearance is not marked and later ones are.

<!-- example: kindle/reference/stream/duplicated_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  std::cout << data.duplicated().to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  false
3  true
4  false
ptype: Series
```
<!-- /example -->

### Example 2

The switches: keep the first unmarked, the last unmarked, or mark every appearance.

<!-- example: kindle/reference/stream/duplicated_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  std::cout << "keep first\n" << data.duplicated(true, false).to_string() << "\n";
  std::cout << "keep last\n" << data.duplicated(false, true).to_string() << "\n";
  std::cout << "keep neither\n" << data.duplicated(false, false).to_string() << "\n";
  return 0;
}
```

Output

```text
keep first
0  false
1  false
2  false
3  true
4  false
ptype: Series
keep last
0  true
1  false
2  false
3  false
4  false
ptype: Series
keep neither
0  true
1  false
2  false
3  true
4  false
ptype: Series
```
<!-- /example -->

### Example 3

Filter with the reverse of the marks to keep one of each.

<!-- example: kindle/reference/stream/duplicated_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  const auto marks = data.duplicated();
  std::cout << data.filter(marks.as_series().logical_not()).to_string() << "\n";
  return 0;
}
```

Output

```text
0  fig
1  apple
2  pear
3  kiwi
ptype: Note
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/duplicated_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.duplicated().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "duplicated: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
duplicated: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`repeated`](repeated.md): every value that occurs more than once
- [`distinct`](distinct.md): each value once
- [`freq`](freq.md): counts

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dtype.html">
    <span class="label">Previous</span>
    <span class="title">dtype</span>
  </a>
  <a class="next-link" href="empty.html">
    <span class="label">Next</span>
    <span class="title">empty</span>
  </a>
</div>

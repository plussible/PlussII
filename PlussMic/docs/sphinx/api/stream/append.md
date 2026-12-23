<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4a19e194127c -->

# Stream::append

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::append(const pluss::kindle::Stream& other) const
```

## What It Does

Joins another stream after this one.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | What to add at the end. |

## Returns

A new `Stream`. The original is unchanged.

## Errors

Raises `pluss::Error` when either side was declared without a value, or the kinds differ.

## Practical Examples

### Example 1

Join two, end to end.

<!-- example: kindle/reference/stream/append_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto more = Stream(pluss::make_series({9.0, 2.0}));
  std::cout << data.append(more).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  1
2  4
3  1
4  5
5  9
6  2
ptype: Series
```
<!-- /example -->

### Example 2

Neither original changes.

<!-- example: kindle/reference/stream/append_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto more = Stream(pluss::make_series({9.0, 2.0}));
  const auto joined = data.append(more);
  std::cout << data.size() << " " << more.size() << " " << joined.size() << "\n";
  return 0;
}
```

Output

```text
5 2 7
```
<!-- /example -->

### Example 3

Missing values come along.

<!-- example: kindle/reference/stream/append_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  const auto more = Stream(pluss::make_series({9.0, 2.0}));
  std::cout << data.append(more).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  NULL
2  4
3  9
4  2
ptype: Series
```
<!-- /example -->

### Example 4

An error: the kinds must match.

<!-- example: kindle/reference/stream/append_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto words = Stream(pluss::make_note({"fig", "apple", "fig"}));
  try {
    std::cout << data.append(words).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "append: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
append: Stream::append: payload kinds must match
```
<!-- /example -->

## See Also

- [`put`](put.md): replace values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="any.html">
    <span class="label">Previous</span>
    <span class="title">any</span>
  </a>
  <a class="next-link" href="arrange.html">
    <span class="label">Next</span>
    <span class="title">arrange</span>
  </a>
</div>

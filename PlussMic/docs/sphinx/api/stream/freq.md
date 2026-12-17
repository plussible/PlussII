<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b65f51f544cb -->

# Stream::freq

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::freq(pluss::kindle::FreqOptions options = {}) const
```

## What It Does

Counts how often each value occurs. The result holds the counts, labelled by the values, most frequent first.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | `pluss::kindle::FreqOptions`, listed below. |

## Options

| Field | Type | Default | Effect |
|---|---|---|---|
| `top` | `std::int64_t` | `0` | Keep only this many of the most frequent values; 0 keeps all. |
| `dropnull` | `bool` | `true` | False counts the missing values as a value. |

## Returns

A new `Stream` of counts whose case labels are the values counted.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Counts of every value.

<!-- example: kindle/reference/stream/freq_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  std::cout << data.freq().to_string() << "\n";
  return 0;
}
```

Output

```text
  fig  2
apple  1
 pear  1
 kiwi  1
Name: freq, ptype: Series
```
<!-- /example -->

### Example 2

`top` keeps only the most frequent ones.

<!-- example: kindle/reference/stream/freq_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  pluss::kindle::FreqOptions options;
  options.top = 2;
  std::cout << data.freq(options).to_string() << "\n";
  return 0;
}
```

Output

```text
  fig  2
apple  1
Name: freq, ptype: Series
```
<!-- /example -->

### Example 3

`dropnull = false` counts the missing values too.

<!-- example: kindle/reference/stream/freq_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << data.freq().to_string() << "\n";
  pluss::kindle::FreqOptions options;
  options.dropnull = false;
  std::cout << data.freq(options).to_string() << "\n";
  return 0;
}
```

Output

```text
3  1
4  1
1  1
Name: freq, ptype: Series
NULL  2
   3  1
   4  1
   1  1
Name: freq, ptype: Series
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/freq_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.freq().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "freq: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
freq: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`distinct`](distinct.md): the values without counts
- [`ndistinct`](ndistinct.md): how many different values
- [`mode`](mode.md): the most frequent value

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fold.html">
    <span class="label">Previous</span>
    <span class="title">fold</span>
  </a>
  <a class="next-link" href="from_shelf.html">
    <span class="label">Next</span>
    <span class="title">from_shelf</span>
  </a>
</div>

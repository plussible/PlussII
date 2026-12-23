<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8fe88df293ab -->

# Stream::flow

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::flow(const std::function<pluss::kindle::Stream(const pluss::kindle::Stream&)>& fn) const
```

## What It Does

Passes the whole stream to your function and returns what it gives, so that your own steps read in order with the built-in ones.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | A function of the whole stream. |

## Returns

The `Stream` your function returns.

## Errors

Raises `pluss::Error` when the function is empty or returns a value that was never set.

## Practical Examples

### Example 1

Chain your own step into a sequence of calls.

<!-- example: kindle/reference/stream/flow_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto top_two = [](const Stream& all) { return all.top(2); };
  std::cout << data.flow(top_two).mul(10.0).to_string() << "\n";
  return 0;
}
```

Output

```text
0  50
1  40
ptype: Series
```
<!-- /example -->

### Example 2

The result may have any length.

<!-- example: kindle/reference/stream/flow_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.flow([](const Stream& all) { return all.head(1); }).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
ptype: Series
```
<!-- /example -->

### Example 3

The function sees everything at once.

<!-- example: kindle/reference/stream/flow_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.flow([](const Stream& all) { return all.sub(all.mean().to_dbl()); }).to_string() << "\n";
  return 0;
}
```

Output

```text
0  0.2
1  -1.8
2  1.2
3  -1.8
4  2.2
ptype: Series
```
<!-- /example -->

### Example 4

An error: the function must return a value.

<!-- example: kindle/reference/stream/flow_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.flow([](const Stream&) { return Stream(); }).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "flow: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
flow: Stream::flow: callback returned undefined. The function must return a value for every call.
```
<!-- /example -->

## See Also

- [`map`](map.md): same length
- [`transform`](transform.md): checked shape

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="floordiv.html">
    <span class="label">Previous</span>
    <span class="title">floordiv</span>
  </a>
  <a class="next-link" href="fold.html">
    <span class="label">Next</span>
    <span class="title">fold</span>
  </a>
</div>

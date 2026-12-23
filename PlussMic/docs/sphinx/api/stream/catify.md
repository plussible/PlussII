<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e8c179d5f323 -->

# Stream::catify

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Stream::catify(std::string_view name =
```

## What It Does

Wraps the stream as a one-column `pluss::kindle::Catalog`, the starting point for adding more columns beside it.

## Parameters

| Parameter | Meaning |
|---|---|
| `name` | The column name. Empty (the default) uses the name of the stream, or `x`. |

## Returns

A `pluss::kindle::Catalog`.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

The column takes the given name.

<!-- example: kindle/reference/stream/catify_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.catify("price").to_string() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [price]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
price                    | Series       | Series[float64]  | 5       | [3, 1, 4, ..., 5]                                
========================================================================================================================
```
<!-- /example -->

### Example 2

Without a name it is called after the data, or `x`.

<!-- example: kindle/reference/stream/catify_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.catify().to_string() << "\n";
  std::cout << data.name("price").catify().to_string() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [x]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
x                        | Series       | Series[float64]  | 5       | [3, 1, 4, ..., 5]                                
========================================================================================================================
========================================================================================================================
kindle::Catalog  keys=1
keys: [price]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
price                    | Series       | Series[float64]  | 5       | [3, 1, 4, ..., 5]                                
========================================================================================================================
```
<!-- /example -->

### Example 3

Text works the same way.

<!-- example: kindle/reference/stream/catify_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.catify("fruit").to_string() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [fruit]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
fruit                    | Note         | Note             | 3       | [fig, apple, fig]                                
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/catify_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.catify().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "catify: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
catify: Stream::catify: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`tabelize`](tabelize.md): a plain column
- [`name`](name.md): name the data

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="cast.html">
    <span class="label">Previous</span>
    <span class="title">cast</span>
  </a>
  <a class="next-link" href="clear_label.html">
    <span class="label">Next</span>
    <span class="title">clear_label</span>
  </a>
</div>

<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 97614789c61e -->

# Stream::extract

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Stream::extract(std::string_view pattern, pluss::msharp::RangeView::Of<std::string_view> names =
```

## What It Does

Pulls parts out of text with a regular expression, one column per captured group.

## Parameters

| Parameter | Meaning |
|---|---|
| `pattern` | A regular expression with one group for each column wanted. |
| `names` | Column names; without them the groups are numbered. |

## Returns

A `pluss::kindle::Catalog`.

## Errors

Raises `pluss::Error` when the values are not text, and when the number of names differs from the number of groups.

## Practical Examples

### Example 1

Each captured group becomes a column.

<!-- example: kindle/reference/stream/extract_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig=3", "pear=12"}));
  std::cout << data.extract("([a-z]+)=([0-9]+)").to_string() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [group_0, group_1]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
group_0                  | Note         | Note             | 2       | [fig, pear]                                      
group_1                  | Note         | Note             | 2       | [3, 12]                                          
========================================================================================================================
```
<!-- /example -->

### Example 2

Name the columns yourself.

<!-- example: kindle/reference/stream/extract_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig=3", "pear=12"}));
  std::cout << data.extract("([a-z]+)=([0-9]+)", {"item", "count"}).to_string() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [item, count]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
item                     | Note         | Note             | 2       | [fig, pear]                                      
count                    | Note         | Note             | 2       | [3, 12]                                          
========================================================================================================================
```
<!-- /example -->

### Example 3

A row that does not match is missing.

<!-- example: kindle/reference/stream/extract_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig=3", "none"}));
  std::cout << data.extract("=([0-9]+)", {"count"}).to_string() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [count]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
count                    | Note         | Note             | 2       | [3, NULL]                                        
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: extraction needs text.

<!-- example: kindle/reference/stream/extract_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.extract("([0-9]+)").to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "extract: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
extract: Stream::extract: expected Note payload
```
<!-- /example -->

## See Also

- [`nt`](nt.md): other text operations

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="exp.html">
    <span class="label">Previous</span>
    <span class="title">exp</span>
  </a>
  <a class="next-link" href="ffill.html">
    <span class="label">Next</span>
    <span class="title">ffill</span>
  </a>
</div>

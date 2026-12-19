<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2f7777d2e098 -->

# Catalog::info

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
void pluss::kindle::Catalog::info() const
```

## What It Does

Prints the catalog as text to standard output: its keys, and for each its kind, element type, length and a preview. The text is the same as `std::cout << catalog` and `display`.

## Parameters

None.

## Returns

Nothing; the summary goes to standard output.

## Errors

Never raises.

## Practical Examples

### Example 1

The summary: one line per key.

<!-- example: kindle/reference/catalog/info_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  data.info();
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, 2]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 2

Keys of different kinds.

<!-- example: kindle/reference/catalog/info_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  data.info();
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [city, score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 4       | [Accra, Tema, Ho, Wa]                            
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, 2]                                     
========================================================================================================================
```
<!-- /example -->

### Example 3

A catalog without a value prints as undefined; nothing is raised.

<!-- example: kindle/reference/catalog/info_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog data;
  data.info();
  return 0;
}
```

Output

```text
kindle::Catalog <undefined>
```
<!-- /example -->

## See Also

- [`info_string`](info_string.md): the same as text
- [`show`](show.md): open the viewer

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="identity.html">
    <span class="label">Previous</span>
    <span class="title">identity</span>
  </a>
  <a class="next-link" href="info_string.html">
    <span class="label">Next</span>
    <span class="title">info_string</span>
  </a>
</div>

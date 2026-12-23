<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9c52b371c186 -->

# ContingencyTable::dims

[Back to ContingencyTable API Reference](../../dataframe_contingency_accessor_api_reference)

## Signature

```cpp
std::vector<std::string> ContingencyTable::dims() const
```

## What It Does

Returns the retained dimension names, in tensor order.

This is the name-side companion to `shape()`, and it also defines the dimension
order used by `to_array()`.

- `dims()` is not just metadata. It is the authoritative axis order for `shape()` and
  `to_array()`.
- `slice(...)` and `marginalize(...)` physically remove dimensions, so `dims()` is one
  of the fastest sanity checks after either operation.
- The one-list constructor preserves your supplied order. The row/column constructor
  retains dimensions as `rows..., columns...`.

## Parameters

`None`

## Returns

`std::vector<std::string>`
    The retained dimension names in their current order.

## Practical Examples

### Example 1

The one-list constructor preserves the supplied dimension order.

<!-- example: table/reference/dataframe_contingency/dims_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
      {"weekend", Shelf(pluss::make_note({"no", "no", "no", "yes", "yes"}))},
  });

  const auto dims = df.contingency({"city", "channel", "weekend"}).dims();
  std::cout << "[" << dims[0] << ", " << dims[1] << ", " << dims[2] << "]\n";
  return 0;
}
```

Output

```text
[city, channel, weekend]
```
<!-- /example -->

### Example 2

The row/column overload retains dimensions as `rows..., columns...`.

<!-- example: table/reference/dataframe_contingency/dims_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
      {"weekend", Shelf(pluss::make_note({"no", "no", "no", "yes", "yes"}))},
  });
  const auto dims = df.contingency({"city", "weekend"}, {"channel"}).dims();
  std::cout << "[" << dims[0] << ", " << dims[1] << ", " << dims[2] << "]\n";
  return 0;
}
```

Output

```text
[city, weekend, channel]
```
<!-- /example -->

### Example 3

`slice(...)` and `marginalize(...)` physically remove dimensions from the retained object.

<!-- example: table/reference/dataframe_contingency/dims_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
      {"weekend", Shelf(pluss::make_note({"no", "no", "no", "yes", "yes"}))},
  });
  auto ct = df.contingency({"city", "channel", "weekend"});
  const auto sliced = ct.slice({{"weekend", "yes"}}).dims();
  const auto collapsed = ct.marginalize({"channel"}).dims();

  std::cout << "[" << sliced[0] << ", " << sliced[1] << "]\n";
  std::cout << "[" << collapsed[0] << ", " << collapsed[1] << "]\n";
  return 0;
}
```

Output

```text
[city, channel]
[city, weekend]
```
<!-- /example -->

## See Also





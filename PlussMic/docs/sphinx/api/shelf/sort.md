<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1e5863ac5e69 -->

# Shelf::sort

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
ShelfSortBuilder Shelf::sort(bool ascending = true, bool nulls_last = true) const
```

## What It Does

Starts sorting the values of the shelf. `sort` itself does not reorder anything: it binds the shelf, the direction and the
`NULL` placement, and returns a [`ShelfSortBuilder`](../../shelf_sort_accessor_api_reference) whose
[`asc`](../shelf-sort/asc.md), [`desc`](../shelf-sort/desc.md) or [`done`](../shelf-sort/done.md) produces the sorted shelf.
The builder also converts to `Shelf` on its own.

- Every method of the builder has its own page in the [`ShelfSortBuilder` reference](../../shelf_sort_accessor_api_reference).

## Parameters

**ascending** (`bool`, default `true`)

The direction used by [`done`](../shelf-sort/done.md) and by the implicit conversion. `asc()` and `desc()` ignore it.

**nulls_last** (`bool`, default `true`)

Where `NULL` values go: at the end when `true`, at the start when `false`.

## Returns

`ShelfSortBuilder`
    The binder. Call [`asc`](../shelf-sort/asc.md), [`desc`](../shelf-sort/desc.md) or [`done`](../shelf-sort/done.md) on it.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Sort ascending, descending and with the builder's own direction.

<!-- example: table/reference/shelf/sort_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({30.0, 10.0, 20.0}));

  std::cout << values.sort().asc();
  std::cout << values.sort().desc();
  std::cout << values.sort(false).done();
  return 0;
}
```

Output

```text
0  10
1  20
2  30
ptype: Series
0  30
1  20
2  10
ptype: Series
0  30
1  20
2  10
ptype: Series
```
<!-- /example -->

### Example 2

Descending order with `false`.

<!-- example: table/reference/shelf/sort_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({4.0, 1.0, 3.0}));
  std::cout << s << "\n";
  std::cout << s.sort(false).done() << "\n";
  return 0;
}
```

Output

```text
0  4
1  1
2  3
ptype: Series

0  4
1  3
2  1
ptype: Series
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/sort_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({4.0, 1.0, 3.0}));
  Shelf bad;
  try {
    std::cout << bad.sort(false).done() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sort: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sort: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`TimeSeriesAccessor::sort`](../shelf-ts/sort.md): order values by a separate time axis.



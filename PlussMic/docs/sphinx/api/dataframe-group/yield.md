<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 082526f1a945 -->

# DataFrameGrouped::yield

[Back to DataFrameGroupBuilder API Reference](../../dataframe_group_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameGrouped::yield() const
```

## What It Does

`yield()` materializes the grouped rows without aggregating them. It is the
"show me the rows as these groups see them" terminal:

- rows are kept at full row grain
- grouping keys become contiguous blocks
- row order inside each group is preserved
- `dropnull` and `sort` from `group(...)` are respected

This is useful when you want grouped row neighborhoods for a follow-up rowwise
operation such as `shift()`, lag/lead construction, within-group comparisons,
or debugging a grouping plan before you reduce it.

## Parameters

This method takes no parameters.

## Returns

`DataFrame`
    A regrouped dataframe at the original row grain. No aggregation happens.
    All original features remain. If `dropnull = true`, rows excluded by null
    grouping keys are omitted from the result.

## Practical Examples

### Example 1

Materialize rows grouped by account.

<!-- example: table/reference/dataframe_group/yield_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tx = DataFrame(
      {
          {"account", Shelf(pluss::make_note({"B", "A", "B", "A"}))},
          {"amount", Shelf(pluss::make_series({20.0, 10.0, 30.0, 40.0}))},
      },
      Shelf(pluss::make_note({"r0", "r1", "r2", "r3"})));

  auto grouped = tx.group({.sort = true})
                   .by({"account"})
                   .yield();
  std::cout << grouped; std::cout << "\n";
  return 0;
}
```

Output

```text
======================
     | account  amount
----------------------
r1   | A        10    
r3   | A        40    
r0   | B        20    
r2   | B        30    
----------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 2

Use `yield()` before a within-group `shift()`.

<!-- example: table/reference/dataframe_group/yield_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tx = DataFrame({
      {"account", Shelf(pluss::make_note({"A", "A", "B", "B"}))},
      {"date", Shelf(pluss::make_timeline({"2024-01-01", "2024-01-05",
                                            "2024-02-01", "2024-02-03"}))},
      {"amount", Shelf(pluss::make_series({10.0, 15.0, 20.0, 25.0}))},
  });

  auto grouped = tx.arrange({"account", "date"})
                   .group()
                   .by({"account"})
                   .yield();

  auto next_date = grouped.features("date").shift(-1);
  std::cout << grouped.assign({{"next_date", next_date}}).features({"account", "date", "next_date"});
  return 0;
}
```

Output

```text
======================================
     | account  date        next_date 
--------------------------------------
0    | A        2024-01-01  2024-01-05
1    | A        2024-01-05  2024-02-01
2    | B        2024-02-01  2024-02-03
3    | B        2024-02-03  NULL      
--------------------------------------
[4 cs x 3 feat]
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_group/yield_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tx = DataFrame(
      {
          {"account", Shelf(pluss::make_note({"A", "B", "A", "B"}))},
          {"amount", Shelf(pluss::make_series({40.0, 30.0, 10.0, 20.0}))},
      },
      Shelf(pluss::make_note({"r3", "r2", "r1", "r0"})));

  auto grouped = tx.group({.sort = true})
                   .by({"account"})
                   .yield();
  std::cout << grouped; std::cout << "\n";
  return 0;
}
```

Output

```text
======================
     | account  amount
----------------------
r3   | A        40    
r1   | A        10    
r2   | B        30    
r0   | B        20    
----------------------
[4 cs x 2 feat]
```
<!-- /example -->

## See Also

- [`DataFrameGroupBuilder::by`](by.md)
- [`DataFrameGrouped::agg`](agg.md)
- [`DataFrameGrouped::transform`](transform.md)
- [`DataFrameGrouped::filter`](filter.md)

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="var.html">
    <span class="label">Previous</span>
    <span class="title">var</span>
  </a>
  <a class="next-link" href="../dataframe-group_accessor_api_reference.html">
    <span class="label">Next</span>
    <span class="title">Group API</span>
  </a>
</div>


<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 98118355ce18 -->

# DataFrame::case_study

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrameCaseStudyAccessor DataFrame::case_study() const
```

## What It Does



## Parameters

`None`

## Returns



## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A case study of a small numeric frame.

<!-- example: table/reference/dataframe/case_study_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 4.0, 9.0}))},
      {"b", Shelf(pluss::make_series({2.0, 3.0, 5.0}))},
  });
  std::cout << frame << "\n";
  std::cout << frame.case_study().at(1) << "\n";
  return 0;
}
```

Output

```text
=================
     | a     b   
-----------------
0    | 1     2   
1    | 4     3   
2    | 9     5   
-----------------
[3 cs x 2 feat]
=================
     | a     b   
-----------------
1    | 4     3   
-----------------
[1 cs x 2 feat]
```
<!-- /example -->

### Example 2

A range of cases with `slice`, counted from zero and excluding the stop.

<!-- example: table/reference/dataframe/case_study_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 4.0, 9.0}))},
      {"b", Shelf(pluss::make_series({2.0, 3.0, 5.0}))},
  });
  std::cout << frame << "\n";
  std::cout << frame.case_study().slice(0, 2) << "\n";
  return 0;
}
```

Output

```text
=================
     | a     b   
-----------------
0    | 1     2   
1    | 4     3   
2    | 9     5   
-----------------
[3 cs x 2 feat]
=================
     | a     b   
-----------------
0    | 1     2   
1    | 4     3   
-----------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/case_study_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 4.0, 9.0}))},
      {"b", Shelf(pluss::make_series({2.0, 3.0, 5.0}))},
  });
  DataFrame bad;
  try {
    std::cout << bad.case_study().at(1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "case_study: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
case_study: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also



<div class="pluss-inline-prev-next">
  <a class="prev-link" href="bucketize.html">
    <span class="label">Previous</span>
    <span class="title">bucketize</span>
  </a>
  <a class="next-link" href="cast.html">
    <span class="label">Next</span>
    <span class="title">cast</span>
  </a>
</div>


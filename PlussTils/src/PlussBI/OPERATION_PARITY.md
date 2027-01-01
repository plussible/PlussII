# PlussBI operation coverage

Open **Data → Operations** or choose **Operations** in the Shape data menu.
Column operations keep the original and require a new name. Table operations
change the current view. Sort before running time-series operations. Periods
count rows, including when timestamps are irregular.

## Registered and result-tested

Each registered operation has a result check in `test/EditorProjectTest.cpp`. The shared
step path also has rejection, undo, redo and save/reopen checks. These are
editor project tests. They do not exercise browser interactions.

| Command | ID | PlussII call | Result |
|---|---|---|---|
| Trim whitespace | trim | Shelf.strip | Text column |
| Uppercase | upper | Shelf.upper | Text column |
| Lowercase | lower | Shelf.lower | Text column |
| Replace text | replace_text | Shelf.replace | Text column |
| Replace number | replace_number | Shelf.replace | Numeric column |
| Convert to number | to_number | Shelf.cast().series | Numeric column, rejects new nulls |
| Convert to text | to_text | Shelf.cast().note | Text column |
| Rename column | rename | DataFrame.rename | Table |
| Remove column | drop_column | DataFrame.drop | Table with at least one column |
| Arithmetic with a constant | calculate | Shelf arithmetic | Legacy shortcut retained in Operations and for saved projects |
| Sort rows | sort | DataFrame.arrange | Table, either direction and null placement |
| Remove duplicate rows | duplicates | DataFrame.drop_duplicates | Table |
| Fill nulls | fill_null | DataFrame.fillnull | Table, number, text, Boolean or calendar date replacement |
| Remove rows with nulls | drop_null | DataFrame.dropnull | Table |
| Fill from previous row | ffill | Shelf.ffill | New column, current row order |
| Fill from next row | bfill | Shelf.bfill | New column, current row order |
| Linear interpolation | interpolate | Shelf.interp | Numeric column, current row order |
| Remove rows with NaN | drop_nan | DataFrame.dropnan | Table |
| Remove rows with infinity | drop_inf | DataFrame.dropinf | Table |
| Replace NaN | fill_nan | DataFrame.fillnan | Table |
| Replace infinity | fill_inf | DataFrame.fillinf | Table, both signs |
| Count non-null by group | group_count | group().by().count | Table |
| Count distinct by group | group_distinct | group().by().ndistinct | Table |
| Numeric summary by group | group_summary | group().by() | Table, sum, mean, median, min or max |
| Convert to date | to_date | Shelf.cast().timeline | Date column, rejects new nulls |
| Date part | date_part | Shelf.tl() | Year, quarter, month, month name, week, day, day of year, weekday, weekday name, weekend, leap year, hour, minute, second |
| Remove duplicates by key | duplicates_by | DataFrame.drop_duplicates(keys) | Table, first or last kept |
| Round, limit to a range, absolute value, log, exponential | round_number, clip_number, math | Shelf.round, clip, abs, log, exp | Numeric column |
| Standardise, scale to 0 through 1 | zscore, min_max | Shelf.mean, std, min, max | Numeric column |
| Title case, text length, text matches pattern | text_case, text_length, text_matches | Shelf.titlecase, length, matches | Text, number or Boolean column |
| Stack columns into rows | stack | DataFrame.lengthen | Table, other columns kept beside each stacked value |
| Percentage change, log return | returns, log_returns | Shelf.ts().returns, log_returns | Numeric column |
| Expanding statistic, exponential moving average | expanding, ewm | Shelf.ts().expanding, ewm | Numeric column |
| Describe numeric columns | describe | DataFrame.describe | Table, one row per statistic |
| Correlation matrix | correlation | DataFrame.corr | Table, Pearson, Spearman or Kendall |
| Covariance matrix | covariance | DataFrame.covar | Table |
| Percentile table | percentiles | DataFrame.percentiles | Table, points typed with commas |
| Frequency table | frequency | Shelf.freq | Table, value and count |
| Skewness and kurtosis | shape | Shelf.skew, kurtosis | Table |
| Resample by date | resample | DataFrame.ts().resample | Hour, day, week, month, year with sum, mean, min, max, first, last, count |
| Split text into columns | split_text | Shelf.split | Separator and name prefix |
| Extract text by pattern | extract_text | Shelf.extract | Regex groups become columns |
| Group into ranges | bucketize | Shelf.bucketize | Range edges typed with commas; result is the range index |
| Excel import (.xlsx) | Add table | loader::load_excel_workbook | Each sheet becomes a table, stored as CSV |
| Unstack rows into columns | unstack | DataFrame.labels().set + unstack | Inverse of Stack |
| Convert to duration | to_duration | Shelf.cast().duration | Whole nanoseconds |
| Pad text to a width | pad_text | Shelf.pad | Left, right, centre, one fill character |
| Data-quality suggestions | Data quality view | cast().series/timeline, drop_duplicates | One-click fixes: convert to number or date, remove duplicate rows |
| Excel sheet picker and header row | Excel import panel | ReadExcelOptions | Sheets chosen, header on or off, header row number; .xls refused with guidance |
| ECDF, rug, point, heat map, cluster map plots | Plot kinds | flash::ecdfplot, rugplot, pointplot, heatmap, clustermap | Swarm and boxen are not separate: Flash draws them as strip and box |
| Summarize groups | group_stats | DataFrame.group().by(keys).agg | Several group columns, several measures, ten statistics |
| Add group statistic column | group_column | DataFrame.group().by(keys).transform | Each row gets its group's statistic |
| Share of group total | group_share | group transform (sum) | Value divided by the group sum |
| Rolling statistic | rolling_stat | Shelf.ts().rolling | Mean, sum, min, max, std, var, sem, skew, kurtosis |
| Random sample of rows | sample_rows | DataFrame.sample | Count and seed |
| Dense rank | dense_rank | Shelf.rank | Numeric column, no gaps between ranks |
| Percentage rank | pct_rank | Shelf.rank | Rank divided by ranked row count |
| Rank | rank | Shelf.rank | Numeric column, average ties, nulls retained, either direction |
| Top rows | top | DataFrame.top | Table |
| Bottom rows | bottom | DataFrame.bottom | Table |
| Pivot table | pivot | DataFrame.pivot_table, labels().reset | Table with row key first, sum, mean or median |
| Standard deviation by group | group_std | group().by().std | Table |
| Variance by group | group_var | group().by().var | Table |
| Moving average | rolling_mean | Shelf.ts().rolling | Numeric column |
| Lag | lag | Shelf.ts().lag | Numeric column |
| Lead | lead | Shelf.ts().lead | Numeric column |
| Difference | diff | Shelf.ts().diff | Numeric column |
| Running sum | cumsum | Shelf.cumsum | Numeric column |
| Running minimum | cummin | Shelf.cummin | Numeric column |
| Running maximum | cummax | Shelf.cummax | Numeric column |
| Running product | cumprod | Shelf.cumprod | Numeric column |

## Shared command contract

The registry lives in [EditorOperations.h](../../include/BI_tools/EditorOperations.h).
The state endpoint supplies field definitions, eligible column lists, choice
values, distinct-column constraints and row-dependent limits. The sidebar
uses one form renderer for Operations and the Sort, Clean, Calculate column
and Summarize shortcuts. Each form references an operation or category ID.
Keep IDs, argument order and choice values stable for saved projects.

Forms post an ID and indexed arguments (`arg0`, `arg1`, …) to `/api/operation`.
This preserves repeated values. The server also accepts the original repeated
`arg` format. Project steps store the ID in `relation` and arguments in
`columns`. Existing dedicated commands retain their saved representation
and delegate to the same handlers during replay.

Counts and periods range from one through the current input row count.
[EditorPolicy.h](../../include/BI_tools/EditorPolicy.h) reserves space for
the pivot key in the grid and bounds the dense matrix by the existing cell
budget. Oversized operations fail before materialization. The editor never
silently reduces the requested result.

Run `python3 test/EditorOperationsHttpTest.py /path/to/pluss_bi_editor`
from this directory to check served form bindings, argument transport, dynamic
limits, rejected requests and compatibility with the dedicated summary endpoint.

## Existing tools outside the registry

| Operation | Current path | Migration work |
|---|---|---|
| Filter | Filter rows | Preserve editable predicates |
| Select columns | Choose columns | Add ordered multiselect |
| Inner, left, right, outer joins | Join tables | Model two sources, key audit and new-table output before migrating |
| Calculated columns, measures, table formulas | Formula | Separate function catalogue for expressions and control flow |

For DOM tests, make jsdom available to Node in a test environment and add
`--controls` to that command. It passes a fresh state from the running editor
to `test/EditorControlsTest.cjs`. The tests check the [shared control registry](frontend/js/controls.js)
against every live operation schema. They check field values and input events,
including simulated drops. Browser layout and native popover positioning
require separate visual inspection. The installed editor needs no Node runtime.

## Formula functions

**Data → Formula → Functions** searches by function name or category.
Insert places the cursor inside a call or wraps the selected expression.
The editor obtains the signatures from `/api/formula/functions`, generated
from the same definitions used for evaluation in `runtime/Formula.cpp`.

Project replay starts from a copy-on-write Nexus. Table transformations
run through `Nexus::apply_`. Previews and measures use `Nexus::evaluate`,
a read-only callback on a named DataFrame. PlussBI parses the expression
and delegates column calculations to the DataFrame's Shelf operations.
Measures use the filtered view and calculated columns use the row order
at their step. The catalogue tests include saved projects with two tables.

Calculate column and Formula share the same expression editor. Expression
accepts typed formulas, field pills and operators. Conditional generates
an `IF` expression. Examples asks Nexus to evaluate candidate formulas on
the first three rows and presents the matches. Supported suggestions include
text case, trimming, length, absolute value, rounding, cumulative sum and
two-column arithmetic. A sample match does not establish intent for every
row. Review the expression before creating the column. Each mode records a
normal `formula_column` step. The browser never evaluates the expression.

| Example | Meaning |
|---|---|
| `[Units] × ["Unit Price"]` | Multiply two fields, quoting a name with spaces |
| `LET(rate, 0.1, IF([Units] > 10, [Revenue] * rate, 0))` | Use a local rate in a conditional column |
| `FOR([Units], ITEM * 2, NONE)` | Bind ITEM to the entire column, with an empty input fallback |
| `MEDIAN(FILTER(data[Revenue], data[Region] == "East"))` | Median of matching revenue values |
| `MOVAVG(data[Revenue], 3)` | Moving average over three rows in current order |
| `UPPER(TRIM(data[Region]))` | Strip outer whitespace and uppercase each region |
| `VAR(data[Revenue])` and `VARP(data[Revenue])` | Sample and population variance |
| `SUM(INTERPOLATE(data[Units]))` | Sum after linear interpolation of missing values |

`AVG`, `AVERAGE` and `MEAN` are aliases. `RANK` and `DENSERANK` use
ascending order. `RANK` averages ties. `ISNULL`, `ISNAN` and `ISINF`
test separate conditions. `FFILL`, `BFILL` and `INTERPOLATE` address nulls.
Time-series periods must be positive whole numbers no greater than the input
length. Formula names and arguments follow PlussBI conventions.

## Remaining blueprint coverage

| Area | Pending point-and-click operations |
|---|---|
| Cleaning | Duration conversion, data-quality suggestions |
| Relationships | Relationship plans, traversal, cardinality and grain audits |
| Reshaping | Unstack, multi-key pivots |
| Ranking | Partitioned rank and custom tie policies |
| Time series | Resampling, period comparisons |
| Statistics | Distributions, hypothesis tests, regression results |
| Modelling | Model fitting, evaluation and prediction tables |

This list tracks the blueprint scope. Full engine parity still requires
checking the individual engine overloads, supported types and options.

## Added 2026-12-22

Slicers and page filters, plot kinds registry (Discrete, Continuous, Mixed, Distribution), KPI card, Table and Matrix visuals (Insert), mark labels on bars and bins, animated bar chart, Animate for any axes plot (including 3D), project Visual defaults (`setDefaults` report command, `defaults` in the project file), Layers list (select, move, remove). Application settings (interface size, autoplay) are stored in the browser only.

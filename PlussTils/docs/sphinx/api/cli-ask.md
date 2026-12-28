# pluss ask

[Back to the command reference](cli.md) · [The pluss command guide](../manual/tils-cli.md)

`pluss ask` is implemented in the C++ `pluss` executable. It composes code for supported PlussII tasks and finds API pages and examples for other questions. It reads the documentation bundled in your download
without a network connection. When online, it checks the published documentation revision at most once every six hours,
caches newer indexes and the pages it uses, and prefers those pages. Publishing new documentation makes it available to
the CLI at its next check; you do not have to download a new binary just to read newer docs. `--refresh` checks now, and
`--offline` uses cached or bundled material without contacting the website.

The installed command does not require Python. Its documentation index is generated when PlussII is built and stored
as a compact inverted index in the download. A query scores matching postings and short titles and paths; it does not
split and scan every page body at runtime. Documentation preparation during a source build may use Python, but `pluss ask`
does not invoke it.

By default it first tries a deterministic composer. One supported family accepts a numeric list such as
`[1, 4, 9]` and combines documented one-dimensional `Series` transforms and reductions. The operations and natural
language aliases are recorded in `PlussTils/docs/ask/series_knowledge.json`; the composer checks each linked API
signature against the bundled documentation's signature block before using it. Series and DataFrame workflows share
typed action checks, so an action cannot consume a result of the wrong kind or shape. The composer refuses a request containing an extra task
it does not understand, rather than silently dropping that task. If it cannot compose the request, it shows relevant
documentation instead. A second family can load a CSV into a `DataFrame`, assign a scaled numeric feature, plot a line
chart, save the chart as SVG, and save the updated CSV. Each generated call is checked against the current API reference.
A third family draws a chart of the columns of a data file (see "Chart a data file" below).
`--search` always selects the search-only path. Code composition uses the operation rules and signatures in your
installed download; refreshed search results can include newer pages from the website.

No question or documentation is sent to an AI provider in these free modes, and no provider account is needed. For
open-ended answers or programs, configure a local Ollama model or your own OpenAI API key. The selected
documentation passages and your question are then sent to that model. The response always lists its source pages and says that generated
code has not been compiled. Use `pluss check` or `pluss run` to verify the result.

## Usage

```text
pluss ask [--search] [--offline | --refresh] [--top 1..8] "question"
pluss ask --example --offline "PlussII topic or method"
pluss ask --json [--offline] "question"
pluss ask --provider ollama --model MODEL "question"
pluss ask --provider openai --model MODEL "question"
```

`pluss ask` needs a question: without one it says so and ends with exit code 2. Use `pluss ask -` to read the question from standard input.
`--top` takes a number from 1 to 8. `--offline` uses only the documentation in this download and contacts nothing on plussii.com; `--refresh` checks for newer published documentation now (otherwise it is checked every six hours); the two cannot be used together. `--json` cannot be combined with `--example` or `--provider`. `--model` is required with `--provider`, and a local Ollama address (`PLUSS_ASK_OLLAMA_URL`, default `http://127.0.0.1:11434/api/chat`) must be a local one. By default no model and no account is used: `pluss` first tries to write the program itself from documented operations, says why when it cannot, and never claims that a program was compiled: check it with [`pluss check`](cli-check.md) or [`pluss run`](cli-run.md).

`--search` explicitly keeps the search-only mode even if a provider was configured. `--top` controls how many pages
the answer may draw from; the default is five. All modes print the documentation revision and source URLs.

`--example` retrieves a complete `int main()` program from the bundled documentation, including documented output
when present. It searches example-bearing pages across PlussQit, PlussMic, PlussMa, PlussAI, PlussPl, and PlussTils.
The program is copied from a source page and may address only part of your request; it is not a newly composed
solution. Check the source link and adapt inputs before running it. No model or API account is used.

## Compose a Series program without a model

```bash
pluss ask --offline "Create a Series from [1, 4, 9], take square roots, then compute the sum and mean"
```

The generated program uses `make_series`, `sqrt`, `sum`, and `mean`. The composer checks the three method signatures
against their API pages and prints those links under the program. Save it as `main.cpp`, then use `pluss check main.cpp`
and `pluss run main.cpp` in a working SDK installation. The composer does not claim to have run the program itself.
Running this example produces:

```text
sum = 6
mean = 2
```

The Series composer understands a numeric list in square brackets and the operations listed in its knowledge file.
It also composes absolute value, square, exponential, logarithm, sine, cosine, hyperbolic tangent, ReLU, cumulative sum,
minimum, maximum, median, product, variance, and standard deviation. To extend it,
add a documented operation and its aliases to that file; the method signature in the bundled API reference must match.
Published documentation updates become searchable at the next revision check, while a **new composer operation requires
an updated PlussII download** containing its rule and checked signature. Other task families need a planner for their
inputs and output types as well.

A second combination transforms the Series and then branches into two reductions:

```bash
pluss ask --offline "Create a Series from [1, 2, 3], take natural logarithm, then compute mean and standard deviation"
```

The generated program was compiled and run against the PlussII 0.0.7 macOS SDK. It printed:

```text
mean = 0.597253
std = 0.555548
```

The shared planner also tracks shape. A full `sum()` returns a scalar `Series`, so a shape-preserving unary method can
follow it:

```bash
pluss ask --offline "Series [1, 4, 9] sum then square"
```

It generates `input.sum().square()` and prints `result = 196`. A one-dimensional-only operation such as `cumsum(0)`
cannot follow that full reduction; pluss ask declines the combination rather than emitting invalid code.

## Ask for one operation in a sentence

A request that is one whole sentence about a single operation is written as a program too. The operation is read from the
words, so the sentence must say all of it: a list in square brackets where the data is a `Series`, a formula in `x` (or `y`) with numbers, `+ - * / ^`,
parentheses and `sin cos tan exp log sqrt abs tanh` where it is an equation, or a CSV file name and the column names where it is a table. Words the request does not account for make `pluss ask` fall back to showing
documentation. The phrasings are listed in `PlussTils/docs/ask/series_patterns.json` and `PlussTils/docs/ask/dataframe_patterns.json`,
and each call is checked against the bundled API reference before it is used.

Before a request is matched, its opening question frame ("what is", "give me", "write a program that") is dropped and other words for the same thing are replaced ("average" for mean, "biggest" for largest, "order by" for sort, "per" for group by, "write them to" for save to, and a percentage such as `5%` is the fraction 0.05). Those lists are in `PlussTils/docs/ask/ask_vocabulary.json`.

A request that names an operation on a list or a CSV file is also read as the data it names plus words, in any order: "the highest entry in [3, 17, 5]", "[5, 2, 8] sorted with the largest first" and "total units for every city in sales.csv" all work. Every word has to belong to the operation, to its choices (such as ascending or descending) or to the few words that only frame a request; one word that no operation accounts for, a second number the program would not use, or a yes-or-no question makes `pluss ask` decline instead of answering something else.

A list can be written in brackets, braces or parentheses, with commas or only spaces, or as a bare run after "of", "in" or "the values": `[3, 17, 5]`, `{3, 17, 5}`, `(3, 17, 5)` and `the values 3 17 5` are the same list. A pair in parentheses stays a point. A greeting at the front and "thanks" at the end are ignored. A request is declined, not answered, when it holds a symbol that stands for nothing here (`%s`, `$`, a backslash), a quote inside a file name, or a number too large to hold; and a root request whose two ends have the same sign, or a line fit whose x values are all equal, ends with a printed explanation instead of a value.

The same reading covers equations and finance: a formula (such as `x^2 - 9`, or `x^2 = 16` for a root) is found wherever it stands, a differential equation `dy/dt = ...` is read with its `y(0) = ...` and its end time, and numbers named by a word (`spot 50`, `volatility 20%`) are taken from wherever they appear. "x^2 - 10 has a root between 3 and 4", "integral from 0 to 3 of x^2" and "what is y at t = 2 if dy/dt = -y and y(0) = 1" are all programs.

| Kind | Request | Calls it writes |
|---|---|---|
| `Series` | `sort [5, 3, 9, 1] in ascending order`, also `descending` | `sort` |
| `Series` | `differences between neighbouring values of [1, 4, 9, 16]` | `diff` |
| `Series` | `index of the largest value in [3, 8, 2, 6]`, also `smallest` | `argmax`, `argmin` |
| `Series` | `reverse the order of [1, 2, 3, 4]` | `flip` |
| `Series` | `subtract the mean from each value of [2, 4, 6, 8]` | `sub`, `mean` |
| `Series` | `dot product of [1, 2, 3] and [4, 5, 6]` | `inner` |
| `Series` | `multiply [1, 2, 3] by 10`, also `divide`, `add 3 to`, `subtract 3 from` | `mul`, `div`, `add`, `sub` |
| `Series` | `values of [1, 5, 8, 12] that are greater than 4`, also `less than` | `masked_select`, `gt`, `lt` |
| `Series` | `reshape [1, 2, 3, 4, 5, 6] into 2 rows and 3 columns` | `reshape` |
| `Series` | `correlation of [1, 2, 3, 4] and [2, 4, 5, 9]` | `pile`, `corrcoef` |
| `Series` | `gradient of the sum of squares of [1, 2, 3] with autograd` | `calc.grad` |
| numeric | `find the root of x^2 - 2 between 0 and 2 with bisection` | `roots::bisect` |
| numeric | `integrate sin(x) from 0 to 3.14159 numerically` | `integ::quadra` |
| numeric | `solve dy/dt = -2y with y(0) = 1 up to t = 2` | `ode::fluxa` |
| numeric | `solve the linear system [[2,1],[1,3]] x = [3,5]` | `lu_solve` |
| numeric | `fit a line through the points (1,2), (2,4.1), (3,5.9)` | `regression::ols_fit` |
| finance | `price a European call with Black-Scholes, spot 100 strike 105 rate 0.03 volatility 0.25 maturity 0.5`, also `put` | `instrument::make`, `market::make`, `Field::price` |
| CSV | `load sales.csv and print it` | `load_csv` |
| CSV | `from sales.csv keep rows where units is greater than 10 and save them`, also `less than`, `at least`, `at most` | `query`, `save_csv` |
| CSV | `from sales.csv sort by revenue and save it as sorted.csv`, also `descending` | `sort`, `by`, `yield` |
| CSV | `from sales.csv group by city and sum units`, also `average`, `maximum`, `minimum` | `group`, `by`, `sum`, `mean`, `max`, `min` |
| CSV | `from sales.csv compute the mean of the units column`, also `sum`, `maximum`, `minimum`, `median` | `features`, `mean` and the others |
| CSV | `from prices.csv compute a 20 row rolling mean of close` | `features`, `ts`, `rolling` |
| CSV | `from sales.csv drop rows with missing values and save` | `dropnull`, `save_csv` |

When a request names no file to save to, the program saves to `filtered.csv`, `sorted.csv` or `cleaned.csv`.

### Example 1: a dot product

```bash
pluss ask --offline "dot product of [1, 2, 3] and [4, 5, 6]"
```

Output

```text
pluss ask composed this program from documented operations (no model request):

#include <pluss/pluss.h>
#include <iostream>

int main() {
  const auto first = pluss::make_series({1.0, 2.0, 3.0});
  const auto second = pluss::make_series({4.0, 5.0, 6.0});
  const auto result = first.inner(second);
  std::cout << result << '\n';
}

Save as main.cpp, then run: pluss check main.cpp && pluss run main.cpp
The program was not compiled by pluss ask.
Docs: bundled with this PlussII download
Sources:
  https://plussii.com/docs/qit/api/series/inner
```

### Example 2: group and sum a column

```bash
pluss ask --offline "from sales.csv group by city and sum units"
```

Output

```text
pluss ask composed this program from documented operations (no model request):

#include <pluss/pluss.h>
#include <iostream>

int main() {
  using pluss::table::DataFrame;
  auto data = DataFrame::load_csv("sales.csv");
  auto grouped = data.group().by({"city"}).sum("units");
  std::cout << grouped << '\n';
}

Save as main.cpp, then run: pluss check main.cpp && pluss run main.cpp
The program was not compiled by pluss ask.
Docs: bundled with this PlussII download
Sources:
  https://plussii.com/docs/mic/api/dataframe/load_csv
  https://plussii.com/docs/mic/api/dataframe/group
  https://plussii.com/docs/mic/api/dataframe-group/by
  https://plussii.com/docs/mic/api/dataframe-group/sum
```

## Compose a DataFrame workflow without a model

```bash
pluss ask --offline "Load monthly_sales.csv, add target as sales * 1.10, plot month against sales and target, save chart to sales_vs_target.svg and save data to monthly_sales_with_target.csv"
```

This plan names every input feature and output file. pluss ask checks the `DataFrame`, plot accessor, and `Studio` API
signatures, then writes a complete program. The input CSV must contain numeric `sales` and a `month` feature. This
family deliberately requires those steps to be stated explicitly; a request with extra steps falls back to sourced
documentation instead of producing incomplete code.

For example, given `monthly_sales.csv` containing:

```text
month,sales
1,100
2,120
3,95
```

The generated program creates `sales_vs_target.svg` and writes:

```text
month,sales,target
1,100,110
2,120,132
3,95,104.5
```

This result was checked by compiling and running the generated program against the PlussII 0.0.7 macOS SDK.

## Chart a data file

```bash
pluss ask --offline "scatter plot of sales against cost from data.csv, save it to chart.svg"
```

pluss ask loads the data file, draws the chart with the documented `DataFramePlotAccessor` call, gives it a headline
and saves it. The kinds it writes are line, scatter, histogram, box and bar. A request names:

| Part | How it is written | If left out |
|---|---|---|
| Data file | `from data.csv` | pluss ask says to name one |
| Kind | `scatter plot`, `histogram`, `box plot`, `bar chart`, `line chart` | a line chart |
| Columns | the plotted columns, then `against`, `vs` or `by` and the x column; several columns are joined with `,` or `and` | pluss ask says which columns the kind needs |
| Options | `with 10 bins` for a histogram | the default |
| Images | `save it to a.svg and b.png` (one `.svg` and one `.png` at most) | `plot.svg` |

Column names keep the capitals you write. The kinds, their phrasings and the call each shape of request uses are rows
of `share/pluss/docs/plot_knowledge.json` in the download, so a new chart is added as data. Charts that are documented
but not written yet, such as a heatmap or a pie chart, are named in the reply.

## When pluss ask cannot write the program

A question that asks for a program or for something to be done, and that no family above covers, gets this reply
before the matching documentation pages:

```text
pluss ask could not write a program for this.
  Writing programs for this is not implemented yet. Below are the documentation pages that match; read an
  example on those pages, or use --provider ollama|openai with your own model.
```

When the question is about a chart and the reason is known (a missing data file, a scatter plot with one column, a
chart kind not written yet), a `Why:` line comes first. A question that only asks what something is or does goes
straight to the documentation pages.

## Use a reviewed algorithm contract

```bash
pluss ask --offline "build me an American option with GBM using finite differences"
```

The bundled contract selects a complete C++ implicit finite-difference solver, explains its required arguments,
and links its algorithm references. It does not infer market parameters from the question. After saving the output
as `main.cpp`, pass the option kind, spot, strike, rate, dividend yield, volatility, maturity, grid sizes, and
maximum stock price at run time. The contract is selected only when the requested method is fully covered. For
example, asking for a payoff plot as well causes pluss ask to decline code composition and show relevant docs.
When the question gives the numbers, the program is written with them already filled in. A contract lists, for each
argument of its template, the words a number can follow, a default, or a rule from other arguments; for the American
option, `price an American put option with strike 100 spot 95 rate 0.05 volatility 0.2 maturity 1 year using finite
differences` gives a program that runs with `put 95 100 0.05 0 0.2 1 200 200 300`, using a dividend yield of 0, 200
stock nodes, 200 time steps and a stock maximum of three times the larger of spot and strike. A question that leaves out
spot, strike, rate, volatility or maturity gets the contract and the argument list instead.
Adding a new reviewed algorithm requires a contract and template in the download; it does not require another
algorithm-specific branch in the C++ command. Numerical tests compare the bundled solver with reference European
values and check its early-exercise bounds.

## Search without a model

```bash
pluss ask --search "How do I load CSV into a DataFrame and plot it?"
```

The command returns matching pages such as `DataFrame::load_csv` and `DataFrame::plot`, with signatures, a concise
description, and links. It ranks exact names and titles above body mentions, and weights rarer matching terms more
strongly. If you mistype a method name, it can suggest a close documented name without silently changing your request.
It does not synthesize code in this mode. Add `--offline` if you want to use only documentation already on your
machine.

## Read the answer as JSON

`--json` prints the answer as one JSON object on standard output, followed by a newline, and prints nothing else there. Messages about a bad option or a missing question still go to standard error and keep their exit codes, so a program can read standard output as a single document. `--json` works with the free modes only: combining it with `--example` or `--provider` is an error and ends with exit code 2.

| Field | Type | Meaning |
|---|---|---|
| `route` | string | `composed` when a program was written from the documented operations, `search` when matching pages were found, `declined` when the request was refused or needs something it does not have |
| `revision` | string | the full 40-character commit the documentation in this download was built from, written in `share/pluss/docs/REVISION`, or `bundled` when that file is absent; otherwise the first twelve characters of the published documentation revision it used |
| `pages` | array | the pages the answer draws from, as many as `--top` allows; each has `slug`, `title`, `url`, `signatures` (an array of strings) and `summary` |
| `program` | string or null | the C++ text when `route` is `composed`, otherwise `null` |
| `checked` | object | what was verified for `program`: `signatures_matched`, `syntax_checked`, `compiled` and `executed`, each `true` or `false`. `pluss ask` does not compile its output, so all four are `false` |
| `message` | string or null | the reason when `route` is `declined`; for an answer from a reviewed algorithm contract, the contract text; otherwise `null` |

Check `route` first. Use `pages` for links, and treat `program` as unverified until `pluss check` has accepted it.

### Example 1

A question the documentation answers: the route is `search`, and `pages` holds the matching page.

```bash
pluss ask --offline --json --top 1 "what does movmean do"
```

Output

```json
{"route":"search","revision":"bundled","pages":[{"slug":"qit/api/series-stat/movmean","title":"Series::StatAccessor::movmean","url":"https://plussii.com/docs/qit/api/series-stat/movmean","signatures":["Series Series::StatAccessor::movmean() const","Series Series::StatAccessor::movmean(std::int64_t window) const","Series Series::StatAccessor::movmean(std::int64_t window, std::int64_t dim) const","Series SeriesStatProxy::movmean() const","Series SeriesStatProxy::movmean(std::int64_t window) const","Series SeriesStatProxy::movmean(std::int64_t window, std::int64_t dim) const"],"summary":"Series Series::StatAccessor::movmean() const\u000aSeries Series::StatAccessor::movmean(std::int64_t window) const\u000aSeries Series::StatAccessor::movmean(std::int64_t window, std::int64_t dim) const\u000a… 3 more signature lines in the reference\u000a`movmean()` computes a trailing arithmetic mean at every position while preserving shape. The default is a three-value window on the last axis. Startup positions use only values that exist. Their divisor is the actual partial-window length, not the requested full window. This avoids implicit zero padding and makes the prefix statistically meaningful."}],"program":null,"checked":{"signatures_matched":false,"syntax_checked":false,"compiled":false,"executed":false},"message":null}
```

### Example 2

A question `pluss ask` can write a program for: the route is `composed`, `program` holds the C++ text, and `pages` lists the pages it was written from.

```bash
pluss ask --offline --json --top 1 "mean of the squares of [1, 4, 9]"
```

Output

```json
{"route":"composed","revision":"bundled","pages":[{"slug":"qit/api/series/square","title":"Series::square","url":"https://plussii.com/docs/qit/api/series/square","signatures":["Series Series::square() const","Series& Series::square_()","Series& Series::square_() const"],"summary":"Series Series::square() const\u000aSeries& Series::square_()\u000aSeries& Series::square_() const\u000a`square()` returns `x * x` elementwise. It is a named primitive rather than `x.mul(x)` or `x.pow(2.0)` for two reasons: - it reads the intent directly, and - its backward is `2 * x`, which is cheaper and more numerically direct than routing a general power rule through `pow()`. Unlike most of the unary math methods, `square()` **preserves the input dtype**. Squaring an `int64` series gives an `int64` series (subject to integer overflow), and squaring a `float32` series gives …"},{"slug":"qit/api/series/mean","title":"Series::mean","url":"https://plussii.com/docs/qit/api/series/mean","signatures":["Series Series::mean() const","Series Series::mean(std::int64_t dim) const","Series Series::mean(std::int64_t dim, bool keepdim) const"],"summary":"Series Series::mean() const\u000aSeries Series::mean(std::int64_t dim) const\u000aSeries Series::mean(std::int64_t dim, bool keepdim) const\u000a`mean()` computes the arithmetic mean, either over the whole `Series` or along one axis. Shape-wise, `mean()` behaves like `sum()`: full reduction returns a scalar, and `mean(dim, keepdim)` removes or preserves the reduced axis depending on `keepdim`. The main extra detail is dtype behavior. A mean is inherently fractional, so integral inputs are promoted in the current CPU implementation instead of staying integral. That gives `mean()` two jobs at once: - it is a reduction, …"}],"program":"#include <pluss/codem/series_factory.h>\u000a#include <iostream>\u000a\u000aint main() {\u000a  const auto input = pluss::make_series({1.0, 4.0, 9.0});\u000a  const auto result = input.square().mean();\u000a  std::cout << \"result = \" << result.item<double>() << '\\n';\u000a}","checked":{"signatures_matched":false,"syntax_checked":false,"compiled":false,"executed":false},"message":null}
```

### Example 3

A request for a program that is not implemented yet: the route is `declined`, `message` says why, and `pages` still lists pages to read.

```bash
pluss ask --offline --json --top 1 "write a program that trains a neural network"
```

Output

```json
{"route":"declined","revision":"bundled","pages":[{"slug":"ai/api/plussai_nn","title":"PlussAI nn","url":"https://plussii.com/docs/ai/api/plussai_nn","signatures":[],"summary":""}],"program":null,"checked":{"signatures_matched":false,"syntax_checked":false,"compiled":false,"executed":false},"message":"pluss ask could not write a program for this."}
```

### Example 4

A question that is not about PlussII: the route is `declined` and `pages` is empty.

```bash
pluss ask --offline --json "what is the weather today"
```

Output

```json
{"route":"declined","revision":"bundled","pages":[],"program":null,"checked":{"signatures_matched":false,"syntax_checked":false,"compiled":false,"executed":false},"message":"The question is not about PlussII."}
```

## Generate with a local model

Install and run [Ollama](https://ollama.com/) yourself, then choose a model that can write C++:

```bash
pluss ask --provider ollama --model YOUR_INSTALLED_MODEL \
  "Write a complete Series example that differentiates a function"
```

The default endpoint is `http://127.0.0.1:11434/api/chat`. Set `PLUSS_ASK_OLLAMA_URL` for another **local** Ollama
port. The question and relevant docs go to the local server. Ollama's model must already be installed; `pluss ask`
does not install or download models.

## Generate with your own hosted API account

Set `OPENAI_API_KEY` in your shell environment using your platform's usual secret handling, then run:

```bash
pluss ask --provider openai --model YOUR_MODEL \
  "Build a Series example that computes a gradient and prints it"
```

This uses your API account and its charges. A ChatGPT subscription does not supply an API key. The key is read from
the environment and is never passed as a command argument. `PLUSS_ASK_PROVIDER` and `PLUSS_ASK_MODEL` can set defaults
so you can subsequently write `pluss ask "your question"`.

The CLI uses the published docs as evidence, but a language model can still make mistakes. Check method signatures
in the printed sources and compile generated programs before relying on them.

## Exit codes

| Code | Meaning |
|---|---|
| `0` | the question was answered |
| `1` | the download or the model could not be used |
| `2` | the command line or the settings are wrong, such as a missing question or `--offline` with `--refresh` |

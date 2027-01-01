# Work with data

```{raw} html
<meta name="pluss-doc-kind" content="guide">
```

[PlussBI editor](editor.md)

**Applies to:** the PlussBI editor.

This page covers everything between loading a table and plotting it: checking it, narrowing it, cleaning it, adding columns, and summarising it. It uses the [sample data](editor-sample-data.md).

## How it works

Your loaded table is never changed. Each command you apply adds a **step**, and the view you see is the loaded table with every step applied in order. The steps are listed under **Applied steps** in the project browser. You can preview the table at any step, move a step earlier or later, remove it, or undo it. Removing a step recomputes the view without it.

![An applied step (1) in the project browser, its effect on the grid (2), and the tools sidebar (3)](assets/bi_steps.png)

## Load a table

Choose **Add table (CSV or Excel)** under **Data sources**.

- A CSV file loads as one table named after the file. A file that is not UTF-8 text is read as Windows-1252, so accented letters stay as written.
- An Excel workbook (`.xlsx`) opens a small panel first. It lists the sheets, so you can choose which to load, and lets you say whether the first row is a header and which row it is. Each chosen sheet becomes its own table.
- **Web address** (a section of the same panel) loads a `.csv` or `.xlsx` file from an address that starts with `https://`. The editor fetches the file itself, so it never has to be on your computer; the table is named after the file. An address on your own computer or network, an address with a user name in it, and a file of any other kind are refused. The limit on rows under **Settings** applies.
- A **SQL dump** (a `.sql` file of `CREATE TABLE` and `INSERT INTO` statements, as database export tools write it) lists the tables it defines, with their columns and row counts, and loads the ones you choose. Each chosen table becomes its own table of the project; a NULL becomes a missing value. A file that ends in `.gz` is unpacked first, whether it holds a dump or a CSV file, and the largest size it may unpack to follows the same limit as any file.
- **Excel: read date-formatted cells as dates** (under **Settings**, **Reading files**) makes a cell that is formatted as a date or time arrive as a date. With it off, such a cell keeps the serial number the workbook stores.
- Text such as `NA`, `N/A`, `None` and `null` is read as a missing value. **Settings**, **Reading files**, **Read NA, N/A, None and null text as missing** turns that off, and **Also read as missing** adds your own texts.
- An older `.xls` workbook is not supported. Save it as `.xlsx` in your spreadsheet program first.

When a project holds several tables, choose one under **Data sources** to work on it. **Tables** under **Home** also removes a table you no longer need, together with its links. A table cannot be removed while a page shows it or a step of another table appends it, and the message names the page or the step; the project always keeps at least one table.

A project stores each table as a Parquet file in the folder beside it, so reopening a project with large tables is quick, and a table read in part stays in part.

## Check the table

Open the **Data** tab and choose **Data quality**.

![The data quality view](assets/bi_quality.png)

The view lists every column with its kind, and counts the null values, NaN values and infinities in it, each with a percentage. In the sample data, `units` has 1 null (2.7 per cent). The line above the list reports the duplicate rows (1).

Below the counts, the **Suggestions** list names fixes that fit what the editor found, each with an **Apply** button. Here it offers "Remove duplicate rows". A text column whose values all read as numbers or dates gets a suggestion to convert it.

## Filter and sort

Open **Home** and choose **Filter**. Choose a column and set its condition. The condition depends on the column: a date column takes a range, with **From** and **Through** dates. Choose **Apply**, and the filter becomes a step.

![The Sort controls](assets/bi_sort.png)

**Sort** orders the rows by a column. **Ascending** and **Nulls last** are switches, and **Apply** adds the step.

## Clean

**Clean**, also under Home, gathers the repairs in three sections.

| Section | What it does |
|---|---|
| Missing values | Fill nulls with a replacement, remove rows with nulls, fill from the previous or next row, or fill by linear interpolation |
| Nonfinite values | Remove rows with NaN or infinity, or replace them with a number |
| Duplicates | Remove duplicate rows |

A null is a missing value, while NaN and infinity are values that cannot be used in arithmetic. The editor keeps them apart, as [Concepts](editor-concepts.md) explains.

## Format numbers

**Data**, then **Format**, changes how numbers look. Choose a scope (the entire table or one column), a style (General, Decimal, Percent or Currency), the decimal places, a scale (thousands, millions or billions, shown with K, M or B), thousands separators, parentheses for negatives, and the currency. Formatting changes only what you see. Calculations keep the original values.

## Assign a column

**Data**, then **Assign**, adds a column in one of three modes. Each use adds one column; to add more, assign again, and every column is its own applied step.

- **Expression** takes a formula, such as one built from the column names and the function list. Choose **Check** to test it, then **Create**.
- **Conditional** builds a column from conditions you set.
- **Examples** builds a column from example values you give.

The sidebar lists the columns and the 117 functions you can insert into the formula; [Formula functions](editor-functions.md) describes each one. In a project with several tables, a formula can read a column of another table as `[Table.Column]`, and the editor takes the value from the row that the table's link points at.

## Summarize

**Data**, then **Summarize**, groups rows and summarises one measure. Choose **Group by** and **Measure** columns, or drag a column header into the field. The operation menu offers a count of non-null values, a count of distinct values, a numeric summary, summarised groups, a group statistic as a new column, and the share of a group total. The result becomes the current view, and undo returns to the original rows.

## Operations

**Data**, then **Operations**, holds every operation in one place.

![The operation menu, opened to Time series, then Changes](assets/bi_operations_menu.png)

1. Open the **Operation** menu (1). It lists categories, each with an arrow. Point at a category (2) to open its list (3), and some lists open further lists (4), as Time series does here into Rolling, Changes, Cumulative and Resample by date.
2. Choose an operation. Its fields appear under **Parameters** (2 in the next picture).
3. Fill them in. **Apply** stays unavailable, and a line under the fields says what is missing, until every required field is complete. A new column needs a name.
4. Choose **Apply**.

To find an operation by name, type in the search box at the top of the menu. The menu then lists every match.

![An operation: the menu (1), its parameters (2) and Apply (3)](assets/bi_operation_form.png)

### Options

Some operations have settings that most people leave alone. They sit in an **Options** section under the required fields, closed until you open it, and each already holds its default. You can apply the operation without looking at them.

![A rolling statistic with its Options open: the form (1) and its Options section (2)](assets/bi_operation_options.png)

Here the rolling statistic offers the smallest number of values a window needs before it gives a result, and whether the window trails the row or is centred on it. Ranking offers where to put missing values, group summaries offer sorting the groups and keeping groups whose key is missing, and a frequency table offers its order, its missing values and how many rows to show. A step saved before an option existed keeps working, and uses the default.

Two operations under **Columns** change how a column is written. **Convert to text** makes a new column that holds the text of a number, flag or date, for a code such as `007` or a key that must match text. **Join two columns as text** writes the values of two columns into one new column with a separator between them, such as a first name and a last name; the separator is part of the step, and a space is a valid choice. **Replace number** and **Replace text** change values in the column itself, in place, instead of adding a column.

The categories are Text, Columns, Rows, Missing values, Nonfinite values, Summaries, Ranking, Reshape, Statistics, Time series, Dates and Numbers.

### Group numbers into ranges

**Group into ranges** turns a column of numbers into a column of ranges. Type the edges, such as `0,40000,80000,120000`, and each value takes the number of its range, counted from 0; a value outside every range is missing. Under **Options**, **Range names** gives each range a name, one for each pair of edges, such as `Low, Middle, High`; the new column is then text, and a list with the wrong number of names is refused.

## Link tables

When a project holds more than one table, the **Relations** button in the Data ribbon, beside **Data view** and **Data quality**, shows how they connect. Each table is a card listing its columns, and each link is a line from a column of one table to a column of another. An arrowhead points at the table whose column holds each value once, the table the other side looks up: `disp.account_id → account.account_id` points at `account`. A link with an arrowhead at both ends, written ↔, is one-to-one. A line with no arrowhead joins two columns that both repeat their values (many-to-many); neither table can be looked up from the other.

![Relations: the Relations command (1), a card for each table (2) and the links, with how each one matches (3)](assets/bi_relations.png)

1. Open **Data**, then **Relations** (1 in the picture). The cards (2) show each table and its columns, and the linked columns are shaded. The blue inspector on the right shows the links you have, the links the data suggests, and a form for a new one.
2. Under **Suggested**, choose **Add** next to a link. A suggestion appears when two tables share a column named like a key, such as `account_id`, and at least one of them holds each value once.
3. Or fill **New link** with the two tables and a column from each, then choose **Add link**. The two columns must hold the same kind of values.
4. Under **Links** (3), each link says how the two sides match: one-to-one, one-to-many or many-to-one, how many rows of the first table find no partner, and how many rows of the second are never used. Choose **Remove** to delete a link.

**Join tables** can match on more than one pair of columns, such as a branch and a date: add a pair under the first one, and a row matches only when every pair does. A long join shows its progress while it runs.

A link describes your data; it never changes a table. It is saved with the project, and it is not part of a table's undo history. When you open **Join tables** for two linked tables, the two key columns are already chosen from the link.

## Combine tables

**Data**, **Tables** has two sections.

- **Append rows** adds the rows of another table to the open one, for data that arrives as one file per year or per branch. The other table must have every column of the open table; its extra columns are left out. The step is saved with the project, and the other table is used as it was loaded.
- **Keep as a table** makes the open table, with every step applied, a new table that starts from those rows. Use it when a later link or join needs a column that a step created, such as a number read from text. The new table appears under **Data sources**.

To add columns of another table beside the rows of the open one, use **Join tables**, which opens from **Relations**.

## Fiscal periods

**Data**, **Fiscal period** adds a column with the fiscal year, quarter or month of a date. **Year starts in** is the month the fiscal year begins; its starting choice is the month set under **Settings**, **Report**. A fiscal year is named for the calendar year it ends in, so a year that starts in April 2024 is fiscal 2025. The month is kept in the step, so changing the setting later does not change a column that already exists.

## Plot columns of a linked table

Once tables are linked, a plot can use columns of any table that a chain of links reaches, such as a column of a table that is linked to a table that is linked to the open one. In the column pickers of **Visuals**, the columns of a linked table appear as `table.column`, after the columns of the open table. Choose one as you would any other, for example `account.frequency` as the category of a plot of `order`.

The pickers also list a column that a step of the linked table made, such as a full name joined from two columns, so a table can be summarised by the name and not only by its key.

The editor joins the linked table onto the page behind the scenes, along the link, so every row of the open table stays and gets the value of its match. No table of the project changes. If one row of the open table matches several rows of the other table, its values repeat once for each match. The shortest chain of links is used, and a message says so when there is none. A page filter, a slicer and a drill-down level can use `table.column` too.

## Where next

- [Build plots](editor-plots.md) draws the cleaned table.
- [Concepts](editor-concepts.md) explains column kinds and missing values.

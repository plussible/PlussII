# Projects built in the editor

```{raw} html
<meta name="pluss-doc-kind" content="guide">
```

[Back to the editor guide](editor.md)

Each entry on this page is a complete report rebuilt in the PlussBI editor from public data, to show what the editor does end to end and to find what it was missing. Every gap an entry found was closed as a general feature, not as a change for that one report, and each entry links to the pages that describe those features.

**Applies to:** the PlussBI editor in the `pluss` download.

## AdventureWorks sales analytics

![The finished report's cover: a world map outline](assets/bi_project_adventure.png)

A sales report for a bicycle company: revenue, profit, orders and returns, a map of customers, product and customer pages, a tree that drills from an occupation to an education level, and an animated race of subcategories by year. Every page was built by hand in the editor, and the report is saved as one shared file.

### Credits

- **The report.** The layout and the questions it answers follow the *AdventureWorks Sales Analytics* report by Disha Jain, published at [github.com/dishajain-dataanalyst/powerbi-adventureworks](https://github.com/dishajain-dataanalyst/powerbi-adventureworks) under the MIT licence. This entry is a reconstruction in PlussBI and is not that author's work or endorsed by them.
- **The data.** The ten tables are the AdventureWorks sample data published by Microsoft for learning and demonstration, read from the report's repository by web address. Nothing is copied into this guide.
- **The map.** Country outlines are the 110 m Admin 0 countries of [Natural Earth](https://www.naturalearthdata.com/), which is in the public domain.

### How it is built

1. **Load by web address.** The ten tables are imported by their addresses ([Work with data](editor-data.md)), so no file is downloaded or kept.
2. **Join into one table.** Sales are joined to products, customers, territories and returns, then given the columns the pages need: a period, a quarter, an income band with named ranges, and the return share of each order line.
3. **Executive page.** Cards for revenue, profit, orders and the return rate, two cards that compare a month with the one before it, a line plot of revenue by month, bars of orders by category and of the top products, a summary table of the top products with their return share, and slicers for year, continent and month ([Plots](editor-plots.md)).
4. **Map page.** A bubble map of orders by country, with a continent slicer.
5. **Product page.** Gauges against targets, a what-if price factor, and plots whose grain the reader switches with a parameter. Picking a product on the executive page and opening this page's tab shows that product.
6. **Customer page.** Cards, a top-customer card, orders over time, pies by occupation and income band, and a top-ten plot of the customers by a measure the reader chooses.
7. **Decomposition page.** One plot that drills from category to subcategory to product.
8. **Hover page.** Hovering a category bar opens a small page of its revenue and orders.

The pages and their controls are described in [Pages and slicers](editor-pages.md).

### What the project added to the editor

| Gap | The general feature |
|---|---|
| Data had to be on disk | Import a table from a web address; append tables and keep the result as a table |
| Text columns that hold numbers | Make a missing or text value a number; read older text encodings |
| Distinct counts | A card or plot can count distinct values instead of summing |
| Ratios of two totals | A card, plot or table column divides one total by another |
| Income bands | Group a number into bands with names for the ranges |
| Reader-chosen measures | Typed parameters that a plot's column or a number setting can follow |
| What-if analysis | A parameter that scales a measure |
| Targets and gauges | A card compared with a target, drawn as a gauge |
| Month over month | A card compared with the previous period, for numeric or text periods, and with a period the reader chooses |
| Top-N tables with ratios | A live summary table with one ratio column, sorted and limited |
| Maps | A bubble map of countries, in the editor and in the shared file |
| Drill-through | A page rule that carries the picked value of a column to another page when its tab is opened |
| Hover pages | A page that opens as a card when the reader hovers over a mark, drawing cards, tables and plots for that mark |
| Customer names | A table can have one row for each value of a column of a linked table, and a card can name a leader from one, including a column that a step made, such as a joined full name |
| Explaining a number | A decomposition tree and key influencers, both reading the plot's drill levels |
| Asking in words | A sentence that adds the plot that answers it |
| Reading dates and names | Excel date cells read as dates; a column converted to text; two columns joined as text |
| Reading the shared file | Enlarging a visual, clearing a pick, grid lines, currency symbols, and a fixed header and tabs |

### Limits

- A bubble map needs country names or codes, and Antarctica is not drawn.
- A summary table has one ratio column.
- Questions asked in plain language and automatic key-influencer analysis are not part of the editor.

## Decision-support benchmark report

A seven-page dashboard over the scale-1 data set of the TPC-H decision-support benchmark: about six million order lines, one and a half million orders, 150,000 customers, 200,000 parts, and the supplier, nation and region tables that link them. The benchmark's published answers to its queries are the check: the report is right only if its numbers match them.

### Credits

- **The data and the queries.** TPC-H is a benchmark of the Transaction Processing Performance Council. The data was produced with the council's published generator and the questions follow its published queries. This entry is a reconstruction in PlussBI and is not endorsed by the council. Nothing from the data set is copied into this guide.

### How it is built

1. **Load.** Eight tables are loaded from CSV files by path, and linked by their key columns in the relations view ([Work with data](editor-data.md)).
2. **One question for each page.** Each page answers one of the benchmark's questions: a pricing summary of shipped items, the unshipped orders of greatest value, revenue by supplier nation, the revenue that a discount change would recover, the customers who return the most revenue, and the share of revenue that comes from promotional parts. A seventh page compares the revenue of each year with the year before.
3. **Shape the data in steps.** Each question is a filter, a join, a calculated column and a summary, written as steps on a table that the page then reads ([Concepts](editor-concepts.md)). A date is cut into a year with **Operations**, **Date part**.
4. **Cards, tables and plots on one page.** Each page puts its headline number, a table and a chart together on cards, in the navy page style ([Pages and layout](editor-pages.md)).
5. **Check against the published answers.** The numbers on the first, third, fifth, sixth, tenth and fourteenth questions' pages were compared with the benchmark's published answer files, and agree.
6. **Share.** The report is exported as one interactive file with **File**, **Share**.

![A statement of loans by length, built the way the year-over-year page is](assets/bi_statement_table.png)

### What the project added to the editor

| Gap | The general feature |
|---|---|
| Two keys to match a row | Joins on more than one column |
| A year from a date | **Operations**, **Date part** |
| Totals that depend on a calculation | **Summarize** with calculations, and the maths and statistics functions of the formula language |
| Statements with named lines | A table of **Statement lines**, built from choices and not typed, with a total, an optional divisor and a number, percent or rate form |
| A year against the year before | **Add change columns**, **Compare periods**, and green and red arrows on the change |
| Meaningless column headings | **Column names** for each table, which leave the data's own names alone |
| Cards that were all one height | Cards with a grid of their own cells, so a number, a table and a chart share a frame |
| Too many bars | A ranked plot draws the 20 largest by default, in the editor and in a shared file |
| A shared file that ignored sizes | A plot's width and height survive sharing, and a narrow screen shows one column |
| File commands hidden in a ribbon | **File** is a menu with submenus |

### Limits

- The formula language has no year or month function; cut the date with **Date part** first.
- A statement table's headings are its groups and the names of its lines, so **Column names** apply to tables of rows only.
- The change arrows are drawn by the table itself; do not also apply the **Cells** arrow rule to the same cells, or each change shows two arrows.

## Retail sales report

A four-page dashboard over the sales of a fictional electronics retailer: revenue and profit by year and by product category, by brand, by customer country and gender, and by store country. It is the smallest entry here, and shows how little a first report needs: four tables, three links and four calculated columns.

### Credits

- **The data.** The four tables are read from files produced with the Contoso Data Generator of SQLBI, which is published under the MIT licence. This entry is a reconstruction in PlussBI and is not endorsed by SQLBI. Nothing from the data set is copied into this guide.

### How it is built

1. **Load.** The customer, product, sales and store tables are loaded from CSV files by path ([Work with data](editor-data.md)).
2. **Link.** In the relations view the sales table is linked to the product, customer and store tables by their key columns, so a plot of sales can group by a column of another table, written `product.CategoryName`.
3. **Calculate.** Four columns are added to the sales table with **Data**, **Assign**, **Expression**: `Revenue` is `[Quantity] * [NetPrice]`, `Cost` is `[Quantity] * [UnitCost]`, `Profit` is `[Revenue] - [Cost]` and `Year` is `YEAR([OrderDate])`. A **Trim** step on the product table removes stray spaces from the category names ([Formula functions](editor-functions.md)).
4. **Overview page.** Two KPI cards, revenue and profit; a column plot of revenue by year; a horizontal bar plot of revenue by category with compact numbers; and slicers for the year, the continent and the category.
5. **One plot for each question.** The product page plots profit by brand, the customer page plots revenue by country and by gender, and the store page plots profit by store country ([Build plots](editor-plots.md)).
6. **Choose the look.** **Settings**, **Report** sets the Teal theme, slicers in a left panel with the pages as buttons in the header, and turns off the hint line ([Pages and layout](editor-pages.md)).
7. **Share.** The report is exported as one interactive file with **File**, **Share** ([Save, share and recover](editor-files.md)).

### Limits

- The report has no map and no time axis finer than the year.
- A plot groups by one column at a time; to group by a pair, add a calculated column that joins them.


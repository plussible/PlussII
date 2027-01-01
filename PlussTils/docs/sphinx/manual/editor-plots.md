# Build plots

```{raw} html
<meta name="pluss-doc-kind" content="guide">
```

[PlussBI editor](editor.md)

**Applies to:** the PlussBI editor.

This page shows how to choose a kind of plot, tell it which columns to use, and change how it looks. Every plot belongs to a page, and [Pages and layout](editor-pages.md) covers the page itself.

## How it works

A plot kind belongs to a **family**, and the family decides what the plot needs from your data.

| Family | What it draws | What you choose |
|---|---|---|
| Discrete | One value for each category | A **Category** column and a **Value** column |
| Continuous | Numeric pairs from each row | An **X axis** column and a **Y axis** column |
| Mixed | The spread of values within each category | A **Category** column and a **Value** column |
| Distribution | How the values of one column are spread | One **Value** column |

A plot is bound to columns, never to values. When the data changes, because you added a step or applied a filter, the plot redraws from the new table.

## Choose a plot kind

Open **Visuals** and choose **Gallery**. The sidebar shows a picture of every kind, grouped by family. Type in the search box to narrow them by name.

![The plot gallery](assets/bi_gallery.png)

You can also open the **Visuals** tab and choose a family, which lists only that family's kinds. Both routes lead to the same choice.

| Family | Kinds |
|---|---|
| Discrete | Column chart, Bar chart, Line chart, Area chart, Pie chart, Bubble map, 3D bar chart, Heat map, Cluster map, Animated bar chart |
| Continuous | Scatter plot, Line chart, Area chart, Step chart, Regression plot, 3D scatter plot, 3D line chart |
| Mixed | Box plot, Strip plot, Violin plot, Point plot |
| Distribution | Histogram, Density plot, Cumulative distribution, Rug plot |

## Bind the columns

After you choose a kind, the sidebar shows its pickers. The picker names change with the family, as the table above shows. The pickers offer only the columns that suit them: a Value picker lists numeric columns only.

Choose **Insert** to add the plot to the current page. To change the columns of a plot that is already there, select it, change the pickers, and choose **Edit plot**.

## Style a plot

Select a plot and open **Visuals**, then **Style**. The sections are:

| Section | What it controls |
|---|---|
| Title | Whether the title shows, its text, a subtitle, its alignment and its text size |
| Bars | The look of bars, columns and similar marks |
| Legend | Whether and where the legend appears (including **Below**, a single row under the plot), the mark beside each name (box or dot) and its frame |
| Axes | The axis lines, **Axis titles** (turn off to leave the titles off) and labels; **Value ticks** writes the numbers as automatic, integer, plain, percent, scientific, engineering, grouped (1,234,567) or compact (1.5M) |
| Grid | The grid lines |
| Mark labels | Numbers written on the bars or bins |
| Animate | Playing the plot over a column, such as a year |
| Background | The plot background |
| Summary cards | The cards above the plots |

![The Style sections](assets/bi_style.png)

Choose **Apply** to apply your changes, and **Reset** to return to the defaults.

Style settings stack. A plot's own settings sit on top of the page's, and the page's sit on top of the project's. That way you set a colour once for the project and change it for one plot only where you need to.

## Choose the statistic and the order

A plot of a number by category sums the number by default. Under **Value**, **Statistic** chooses the sum, mean, median, minimum, maximum, count of values or count of distinct values, and **Category order** chooses the order as the data gives them, by name, largest first or smallest first. **Categories shown** keeps only the first categories in that order, so largest first with 10 gives a top ten. A text column can be the value of a plot; it is then counted by its distinct values unless **Statistic** says count. **Multiply by** scales each category by a number or a parameter, and **Divide by the same statistic of** turns the plot into a ratio of two columns of the table, such as returned units over ordered units. A shared file follows the sum and the distinct count, so a plot with another statistic is shown as it was when shared. A plot that ranks its categories (a top-ten bar chart, for example) draws the 20 largest unless you choose another number under **Categories shown**, in the editor and in a shared file alike, so a column with thousands of values never turns into a thousand bars.

To set these once for a column, use **Settings**, **Column defaults**: choose the column, a statistic, an order and **Set**. Every plot of that number or by that category uses them unless the plot says otherwise in Style.

## Draw a bubble map

A **Bubble map** takes a text column of country names and a measure. It draws the countries of the world, fills the ones in the data, and places a bubble on each whose area follows its value. A country is found by its common name, its formal name, or its two- or three-letter code, in any case. A name that is not a country is refused, and the error names it. The map covers every country except Antarctica. In a shared file the map follows the slicers, and a click on a bubble filters the other plots like a click on a bar.

## Summarize a table

A **Table** shows the rows of its table. Choose a column under **One row for each** and it shows one row for each value of that column instead: each column chosen under **Columns shown** is summed when it holds numbers and counted by its distinct values when it holds text. **Columns shown** holds the chosen columns as small chips, each with a cross to remove it, and a list that narrows as you type adds another, so a table of any width takes the same two controls. Under **Column names**, the same kind of list picks a column and a text box gives the name the table shows over it. **Calculated columns** adds columns that are worked out from the totals of the columns of each group: each has a name, a formula and a **Show as a percent** tick. A formula reads a total as `data[column]` and may use numbers, `+ - * / ( )` and `SUM(data[column])`, the total over every group. `data[returns] / data[units]` is returns over units for each group, and `data[sales] / SUM(data[sales])` is each group's share of the whole. **Insert a column** puts a column into the formula where the cursor is. The totals row of a calculated column is its formula on the totals of the columns (for the groups shown, with **Total only the rows shown**; a share then reads as the part of the whole those groups hold). **Sort by**, **Largest first** and **Rows shown** pick the rows that remain. **Statement lines** turns the table into a statement: each line is `label = formula` over the totals of each group, one line to a row, with the groups as columns, as in `Net Sales = data[net_sales]` or `GM % = data[gross_margin] / data[net_sales] : percent`. End a line with `: percent` to show a share as a percent, or with `: rate` to show a value per unit in plain decimals, without the scale of the amounts. **Add change columns** compares the last two groups. Amounts read in the number format of their column. A summarized table follows the slicers of a shared file; a table of rows is shown as it was when shared.

### Open each row into more rows

Under **Then open each row by**, choose a second column (or a parameter that holds one, such as a choice made on the page). Each row of the table then carries a **+**. Choosing it opens the rows of that second column under the row, with the same columns and totals counted for those rows only; choosing **−** closes them again. The second column must differ from **One row for each**; the table says so when it does not. The shared page shows the same **+** and the same rows.

### Show amounts in thousands, millions or billions

Under **Show amounts in**, choose **Thousands**, **Millions** or **Billions** and every total of the table is written in that unit with no letter after it, using the decimals set under **Decimals of calculated columns**. A total of 71,330,000 in millions reads 71.33. Say the unit in the column name, for example `net_sales = Net Sales (M)`. Ratios and percents are not scaled. The same choice serves a statement.

To drop the letter in a column format instead, choose a scale under **Number format** and clear **Show the unit letter (K, M, B)**.

## Colour cells by a rule

A Table or Matrix can colour its cells. Select it and open **Visuals**, **Table** or **Matrix**, **Cells**.

![A table whose amounts are shaded by a colour scale](assets/bi_cond_format.png)

- **Rule** chooses **colour scale** (the larger the number, the stronger the colour), **greater than** or **less than**.
- **Than** is the number to compare with. It can be `@name`, a parameter. It is not used by the colour scale.
- **Colour** is the colour of the cells that earn one.
- **Only in column** limits a table to one column. Leave it empty for every number column. A matrix colours every cell.

**Show missing values as** sets the text a missing cell shows, a dash by default. Set it under **Settings**, **Visual defaults** to change it for every table and matrix.

## Keep a number card's parts apart

A number card is made of boxes. The name with its badge, the headline number and the comparison line are boxes stacked from top to bottom with a gap between them, and the whole stack sits in the middle of the card. The trend has a box of its own. On a card whose lines start at the left edge, the trend box sits at the right, beside the text, and the headline and the comparison line shrink to stay clear of it. On a centred card the trend box runs along the bottom.

Every box has a **margin**, the empty space outside it that keeps it from touching its neighbours, and **padding**, the empty space inside it between its edge and what it holds. The trend line and its faint area are drawn inside the padding, so they never touch the edge of the card or the number.

### Move, resize and write in a box

Select a number card, then work on its boxes directly on the card:

- **Move a box** by dragging its body. The pointer shows a move cursor. The box snaps to the middle and edges of the card and to the edges and middles of the other boxes; hold **Alt** while dragging to place it freely.
- **A box moves with what it holds.** While you drag, the trend line or the text travels with its frame, and stretches with it when you resize, so nothing is left behind.
- **Resize a box** by dragging its bottom-right corner. The pointer shows a diagonal resize cursor. The corner snaps the same way.
- **Add a text box** by double-clicking an empty place on the card. A box of default size appears there.
- **Write in a text box** by double-clicking it. A small bar opens above it with the text, **L**, **C** and **R** to align the text left, centre or right inside the box, **T**, **M** and **B** to place it at the top, middle or bottom of the box, and **Pad −** and **Pad +** to change the space between the box's edge and its text. Press Enter or click away to keep the text; press Escape to cancel. Clearing the text and pressing Enter removes the box.

A text box may use `{name}`, `{value}` and `{note}`. They stand for the card's own name, its headline number and its comparison line, so the usual lines of a card can be laid out as boxes of their own. Turn off **Name, number and comparison as standard lines** under **Style** to leave the layout to the boxes.

A card lined up in the centre keeps its trend in a band along the bottom, and its name, number and comparison shrink to fit in the room above the band, so the trend never sits behind the number. A card lined up on the left keeps the trend in a box at the right.

**Same layout for the other cards** (under **Apply** when a number card is selected) copies the selected card's line-up, standard-lines setting, text boxes and trend box to every other number card on the page. Each card keeps its own column, name and comparison.

The box that holds the trend sits underneath the text boxes, both in the picture and when you click, so text on top of a trend stays easy to select. Text boxes and the trend box keep their place as shares of the card, so they scale with it.

## Draw trend lines, grids and every point

A line or area plot can show a **Trend line**, a straight line fitted through its points, under **Style**, **Series**. Under **Style**, **Grid**, **Horizontal** and **Vertical** draw grid lines across the plot. For a bar chart whose bars run sideways, the value axis is the vertical one, so turn on **Vertical** to see lines at the values. A line plot draws every point in time order, however many there are, and **Categories shown** above 20 keeps that many categories.

## Draw several lines, curves and names at the line ends

A line plot can hold more than one measure. Under **Style**, **Lines**, **More lines** lists the columns drawn beside the plot's own, each in the next colour of the series palette and named in the legend. **Divide every line by the total of** reads every line as a percentage of another column in the same category, such as a margin and a profit each as a share of the sales. **Smooth curves** draws each line, and the edges of a ribbon's bands, as curves through the same points. **Name each line at its end** puts a coloured tag with the line's name after its last point. **Tint under each line** fills the space between a line and the bottom of the plot with a light tint of the line's colour. **Show values**, under **Mark labels**, writes the value at each point, and on a ribbon writes the height of each band at each category. A column that is not in the table is refused.

## Draw one bar of all the categories

A stacked bar chart normally draws one bar for each category. Turn on **One bar of all categories**, under **Style**, **Bars**, to add the categories together: a single bar, named for the value, whose layers are the totals of each layer. With the **100% stacked bar chart** the layers read as shares of that bar, and **Show values** writes each share inside its segment. To let a reader switch what the layers are, make a choice parameter that lists the columns (see Change values with parameters) and press its **Layers** button while the plot is selected.

## Colour the series

A bar or line colour can be chosen by name from a menu of named colours, or by a custom colour next to it. **Reset** returns the default.

## Draw a reference line

Under **Style**, **Reference lines** holds one row for each line drawn over a plot. Press **Add a reference line**, choose **Horizontal line at**, **Vertical line at** or **Inclined line**, and give where it lies and a label shown beside it. An inclined line takes a slope and an intercept. A row with nothing in it draws nothing, and the cross removes a row. Turn on **Choose the look of the lines** to set the colour, width and dash length of all of them. A project saved with the earlier separate boxes opens with one row for each line it drew.

## Names that changed

Earlier versions of the editor held each ratio of a table as a numerator, a divisor, a name, a percent switch and a share switch, up to six times. These are now one **Calculated columns** list. A project saved with the old settings opens with each ratio as one calculated column of the same name, for example `data[returns] / data[units]` for a ratio and `data[sales] / SUM(data[sales])` for a share, and the next save writes them in the new form.

## Add a data bar

In a **Table**, **Cells**, the rule **data bar** draws a bar in each cell whose length follows the number, so a column reads like a small bar chart. **Only in column** limits it to one column. The rule **bar beside value** draws the same bar to the right of the number instead of behind it, so the number stays easy to read; the bar is as long as the cell's share of its column, measured from zero when every number is positive.

## Ask a question

**Visuals**, **Ask** takes a plain sentence and adds the plot that answers it. Name the columns of the page's table and say what to work out, such as "total Revenue by Country", "top 5 ProductName by Profit", "average Revenue by Month as a line" or "how many rows by Category as a pie". The answer is added to the page as an ordinary plot, which you can then style, move or remove. Ask reads the columns of the page's own table, and a question that names a column that table does not hold is refused with a message.

## Open a number into its parts

**Visuals**, **Breakdown** holds two plots that explain a measure.

- **Decomposition tree** opens a total into its parts. **Break down by** is the first level and **Value** is the measure. Under **View**, **Interactions**, **Drill**, add the further levels, broadest first, and each part shows its value and its share of its group, down the levels. A part that is too small to list is counted in a line that says how many were left out.
- **Key influencers** ranks the values of columns by how far the measure moves when a row has that value. **Explain by** is the column and **Number** is the measure; further columns come from the drill levels. Each row lists the value, the average of the measure for rows that have it, the average for the other rows, and the number of rows. **Influencers listed** and **Fewest rows a value needs** under **Style**, **Key influencers** set how many values show and how small a group may be.

Both read the drill levels of the plot, so the levels are set where every other plot sets them.

### Show a table as a statement

A statement is a table whose rows are lines you name and whose columns are the groups, such as the years of a report. Choose the group under **One row for each**, then build the lines under **Statement lines**.

![A statement of loans by length: the table (1) and the Statement lines section (2)](assets/bi_statement_table.png)

Each line has a name and three choices, so you never type a formula:

- **Total of** is the column to add up for each group.
- **Divided by** is a second column. Choose it and the line shows the total of the first over the total of the second, such as the monthly payments over the amount lent. **Nothing** leaves the plain total.
- **Shown as** is **Number**, **Percent** for a share, or **Rate** for a value per unit in plain decimals.

**Add line** adds a row of choices and **×** removes one.

![The Statement lines section: one block for each line (2), beside the table it builds (1)](assets/bi_statement_lines.png)

Turn on **Add change columns** and the table adds **Change** and **Change %**, comparing the last two groups. An increase is marked with a green ▲ and a decrease with a red ▼. Only the arrow is coloured; the number keeps the table's ink. A line shown as a percent or a rate has a change but no change percent, so that cell reads —.

**Compare periods** set to **Previous** shows only the latest group, the group before it under the name written in **Name of the earlier period**, and the change between them. Use it when a report has many periods but the reader wants this one against the last. A shared file draws the same table, including the arrows.

### Rename the columns of a table

A table shows the column names of its data, which are often codes. Under **Table**, **Column names** lists every column with a box beside it. Type the name readers should see and leave a box empty to keep the column's own name. The data keeps its own names; only this table's headings change, and a shared file shows the new ones.

![A table with friendly headings (1) and the Column names boxes that set them (2)](assets/bi_column_names.png)

Column names apply to a table of rows. A statement table takes its headings from the groups and the names of its lines.

## Choose a theme

Under **Settings**, **Visual defaults**, the theme buttons (**Ice**, **Paper**, **Slate**) set the background, the axis colour and the grid lines of every visual in the project. A plot that sets its own value keeps it, and **Reset** removes the defaults again. To keep your own theme, set the defaults you want, type a name and choose **Save as theme**. Saved themes are kept with the project, listed beside the built-in ones, and removed with **×**.

## Lay out a page

A page is a grid of twelve columns, so a row divides evenly into halves, thirds and quarters. A plot is two to twelve columns wide, and a card starts a quarter of the page wide, and its height is chosen in steps between a minimum and a maximum, so plots line up whatever their size. Drag the corner of a plot or use the arrow keys on its resize button to change it, and use **Layout** to choose a fixed arrangement of cells. In a shared file the width and height you gave a plot are kept, and on a narrow screen the page falls back to one column. To put a headline number, a table and a chart in one frame, see [Group plots on a card](editor-pages.md).

## Where next

- [Pages and layout](editor-pages.md) arranges plots on a page.
- [Concepts](editor-concepts.md) explains why the Value pickers list only numeric columns.

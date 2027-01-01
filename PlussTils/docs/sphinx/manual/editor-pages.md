# Pages and layout

```{raw} html
<meta name="pluss-doc-kind" content="guide">
```

[PlussBI editor](editor.md)

**Applies to:** the PlussBI editor.

A page is where plots, KPI cards, tables and matrices come together. This page adds them, arranges them, and narrows what a page shows with a page filter and slicers.

## How it works

A project holds one or more pages, shown as tabs along the bottom of the Pages view. Each page has a table as its source, and everything on the page draws from that table. A page shows summary cards at the top (here the total units, the average units and the row count), and your plots below them.

![A page with two plots and a slicer](assets/bi_slicers.png)

## Add a page

Choose **View**, then **New page**, or the plus button at the end of the page tabs. The pages list in the project browser has a search box for projects with many pages.

## Add visuals

Choose a family on the **Visuals** tab (Gallery, a chart family, KPI, Table or Matrix). Each opens its own settings in the sidebar, and **Insert** there adds the visual to the current page.

| Command | What it adds | What you choose |
|---|---|---|
| Plot | Any plot kind from the gallery | See [Build plots](editor-plots.md) |
| KPI | One headline number, compared with a target | The **Value** column; a text column is counted by its distinct values |
| Table | The rows and columns of the page's table | Nothing: choose **Insert** |
| Matrix | One value for each pair of a row column and a column column | **Rows**, **Value** and **Columns** |

![A KPI card, a table and a matrix on a second page](assets/bi_summary_page.png)

A table that is too long is cut at a row limit and says how many rows exist, so a cut is never silent. A table's dates read as dates, and missing values show as dashes.

To arrange the visuals, drag a visual by its handle, and drag its corner to resize it.

### Card settings

A card has a few settings under **KPI**. **Target** is a number or a parameter, and the card shows the difference from it. **Compare with** chooses **target** or **previous**; with **previous** and a **Period column** (a year, a month number, or text that sorts in time order such as `2022-05`), the card shows the latest period among the rows it is given, with the difference from the period before it. When the page has a slicer on the period column, that slicer chooses the current period instead, and the card still compares it with the period before it, whatever the slicer hides. **Multiply by** scales the number by a figure or a parameter, which is how a what-if slider moves a card. **Divide by the same statistic of** divides by the same statistic of another column, so a card can show a rate, such as returned units over ordered units. **Unit after the number** writes a unit such as `%` or ` units` beside the value. **Trend behind the number** draws the periods of the **Period column** as a small line behind the number. **Number colour** sets the ink. **Show the leader among** adds a second line that names the value of a column with the highest total, such as the product that leads in revenue; the column can be one of a linked table, such as a customer's full name. **Divide by the same statistic of** and the leader column can both come from a linked table, and then the number follows the slicers through the links. **Show as** chooses **number** or **gauge**; a gauge draws the value on a dial from **Gauge from** to **Gauge to**, with a mark at the target. A shared file rebuilds a card from the rows that pass its slicers, so all of these follow the reader's choices.

## Group plots on a card

A card is a frame with a grid of its own cells, so a headline number, a table and a chart can sit together and read as one answer. A card takes one place on the page, or several merged cells of it, however many plots it holds. Open **Insert**, **Card**.

1. Under **New card**, point at the grid to choose how many columns and rows the card has, such as four by one, and click. An empty card appears, and each of its cells reads **+ Add plot**. **Custom** takes typed columns and rows for a size the picture does not show.
2. Choose **+ Add plot** in a cell to put a plot there. A plot fills its cell.
3. Select a plot in the card and **Card** offers more choices. **Reshape** changes the card's own grid, and is refused while a plot sits in cells the smaller card would not have. **Cover of this plot** makes the selected plot span several cells. **Free the plots of** the card shows its plots on their own again.

A page is laid out in two steps. **View**, **Layout** divides the page into rows and columns, and **Merge cells** joins cells into one block, such as the whole top row. Each card is then placed in a cell or a merged block, and its own grid divides that block. A dashboard of four headline numbers over two columns of content is a page of two rows and two columns, with the top row merged across, a card of one row and four columns in the top block, and one card in each block below it.

### Cards inside cards

A card can hold another card in one of its cells, to six levels, so one part of a block can be divided again and sized on its own without touching its neighbours.

1. Click an empty cell of a card. The cell is picked and the page shows its name.
2. Choose **Insert**, **Card**, and the shape. The new card is made in the picked cell, inside the card, instead of on the page.
3. Plots go into the cells of the inner card in the same way, by clicking an empty cell of it.

An inner card follows the card it hangs from: it moves with it, and it has no cell of the page of its own. Its dividers resize its own columns and rows, so they never move the cells of the card around it. Where cards sit inside each other, the move and remove buttons of each stand one button-width further left than those of the card around it, so none covers another. Reshaping a card is refused while an inner card sits in cells the smaller card would not have. A card with cards inside it cannot be removed until those are removed, and an inner card can be removed only when it holds no plots.

Drag the handle at the top of a card to move the whole card; a plot inside a card stays in its card. The grip and the remove button of a card appear when you point at it. Removing a card never removes its plots.

## Lay out a canvas page

A canvas page has no rows and columns. It is one fixed stage, as large as the window allows, that holds sections, and each section holds cards. Open **View**, **Canvas page** to add one next to the page you are on. Pages with a grid keep working as they were.

### Sections

A section is a plain block of the stage. Sections never overlap, and one cannot sit inside another. Space on the stage may stay empty.

1. Choose **Insert**, **Section**. A small box follows the pointer.
2. Click where the section should go. It lands in the free space under the pointer: it keeps its size, takes the size of the gap when the gap is smaller, and its edges snap onto a neighbour or the edge of the stage when they are close. While the box is carried, a green outline shows where it will land and a red one shows that there is no room there. Press **Escape** to put it down.
3. Click the grip (⠿) in a section's title strip to focus the section: it gets an outline. To move it, press the grip and move; the section lands where you let go. If no space is free there, nothing moves: make room by resizing its neighbours first.
4. Drag the right or left edge to change the width, the bottom or top edge to change the height, and the bottom right corner to change both. A neighbour in the way gives up the width or height the section takes, down to a small minimum, and the edge stops there. Free space is used first.
5. **Show sections** in the **View** ribbon makes the borders of every section blink for a few seconds, so empty ones are easy to find.
6. The **×** in the title strip removes a section once it holds no cards.
7. Double-click a section's name to give it your own name. Press Enter to keep it and Escape to put the old one back. The name must be new on the page and at most 64 characters long. A project saved with the older names `Container 1`, `Container 2` and so on shows them as `Section 1`, `Section 2`.

A section or card background or text colour that was never set stays unset: **Reset** next to a colour removes it, and changing another field of the same box does not turn an unset colour black.

### Cards

Every plot, number card, table and text on a canvas page is a card: a box with its own border. A card sits in a section, and stays inside it.

1. Choose **+** in a section's title strip, then a plot kind, then **Insert**. The card takes the first free place in the section.
2. Move a card with its grip (⠿): click it, carry it into any section, and click. Cards never overlap and never leave their section.
3. Drag a card's edges and corner to resize it, in the same way as a section.
4. Choose **▦** in a section's title strip to give all its cards equal sizes. The cards share the section equally: a section drawn wide and short on your screen puts them side by side (four cards take a quarter each), a tall one stacks them, and a mixed shape uses rows and columns. Dragging a card's edge afterward overrides the equal sizes for that card.
5. Under **Style**, **Background**, each card has its own **Border** (none, thin, bold or dashed) and **Border colour**, **Alignment of the content**, **Text colour** and **Font**. **Card margin** sets the gap, in pixels, between the card and the edge of its section. **Coloured edge** draws a coloured strip on the side you pick with **Edge on** (top, left, right or bottom). **Line above the content** turns off the thin rule that separates a card's top from its content.

There are no grids and no nested cards on a canvas page. To show several things as one block, put each in its own card, set the borders of the inner cards to none and keep the border of the outer one.

A shared dashboard file draws a canvas page as it stands: each section and card at its place on the stage.

### Pockets

A card holds pockets, the way a page holds paragraphs. A new card has one pocket, the main one, that holds its plot, number or table and fills the card. More pockets hold text.

1. Choose **¶** in a card's title strip, or double-click a bare part of the card, to add a text pocket. The main pocket gives up the lower third of the card, and the new pocket takes it.
2. Double-click the text of a pocket to edit it where it sits. Press Enter or click away to keep the words, and Escape to put the old ones back.
3. Drag the edges of a pocket to resize it. Pockets never overlap and never leave their card. **▦** in the card's strip gives all its pockets equal sizes.
4. The **×** in a pocket's corner removes it. The main pocket cannot be removed.

### Focus and Style

Whatever is in focus decides what the Style panel in the right-hand column shows.

1. Click the grip (⠿) of a section or a card to focus it. Click a pocket to focus the pocket. Escape or a click on the bare stage clears the focus.
2. The Style panel is the same for a section, a card and a pocket: margin, padding, border, border colour, background, alignment, text colour, font and text size.
3. Text settings (alignment, text colour, font, text size) pass down: a pocket takes its card's, and a card takes its section's, unless it sets its own. Margin, padding, border and background belong to the one box.
4. Margin keeps a pocket away from its neighbours and from the edge of its card, and padding keeps all the pockets of a card away from the edge of the card.

## Resize the cells of a page by dragging

A page of rows and columns, and each card on it, can be resized with the pointer. Point at the edge between two cells and a thin bar appears; the pointer changes to show which way it moves. Nothing needs to be typed, and there is no resize command in **Layout**.

**Table 1. What each divider does**

| Divider | What dragging it does | What it stores |
| --- | --- | --- |
| Between two columns of the page | The column on one side grows and its neighbour shrinks by the same amount. The page keeps its width. | Shares of the width, such as `1,2,1,1`. |
| Between two rows of the page | The row above grows and the row below shrinks by the same amount, so the page keeps its height. Each row then keeps the height it shows. | A height in rem for each row. A row set to `0` fits its content. |
| Between two rows inside a card | The two rows trade height in the same way, inside the card. | Shares of the card's height. |
| Between two columns inside a card | The two columns trade width in the same way, inside the card. A card of three KPI cards can give each its own width. | Shares of the card's width. |

Only the two tracks beside the divider change; every other column and row keeps its size. A column never gets narrower than a quarter of an even share, and a row never gets shorter than what it holds, so the drag stops there instead of cutting the content.

### Merged cells

A divider is drawn only where it separates two different cells. Where a cell is merged across several columns or rows, no bar crosses it, and a divider that is cut by a merged cell is shown as separate pieces along the real edges. Any piece moves the whole column or row it belongs to, so every cell in that column or row changes together. The page and every card follow this one rule, so a merged cell behaves the same everywhere: a piece above the merged cell and a piece below it are separate bars that move the same column, and the merged cell stretches or shrinks with it. To size the part below a merge on its own, put a card in that cell, which has its own columns and rows.

### Room inside a card

**Layout** with a card selected also has **Padding and gap**, two numbers in rem separated by a comma: the margin between the card's edge and its cells, then between its cells. Leave it empty for the defaults. The values are kept with the card and apply in a shared file.

### Keyboard and reset

1. Select a bar with the Tab key and press the arrow keys across it. A column bar moves by one twentieth of the page width; a row bar moves by two rem.
2. Double-click a column bar to make every column an equal share again. Double-click a row bar to let every row fit its content again.
3. Choosing a new number of columns or rows in **Layout** makes the cells new, so sizes and merged cells start again.

### Where the bars do not appear

A locked page shows no bars. A page without rows and columns (a flowing page) has no cells to divide; each plot there is resized with the handle at its corner. A card has bars between its rows only: its columns share the card's width evenly, so a card needs no column bars. The shared copy of the project keeps the sizes the page was saved with.

### Make a table fill its cell

A table normally takes the height of its rows. Turn on **Fill the card height** under **Style**, **Table** and its rows spread over the whole cell, so a tall cell has no empty space below the table. **Folded corner** adds a folded corner at the top right of a table, and **Own card inside a card** gives a plot its own frame inside a larger card.

## Narrow what a page shows

Open the **View** tab.

- **Page filter** keeps only the rows that match a condition, for everything on the page at once. Choose a column, a condition and a value, then **Apply**.
- **Slicers** put a control on the page, so that whoever reads it can narrow the rows by choosing a value. Choose a column, then **Add slicer**.

## Filter one plot from another

On a page with several plots, a click in one plot can narrow the others. This is cross-filtering.

![The Interactions command (1), the plot with the WX bar picked (2), the other plots showing only its rows (3) and the Interactions section (4)](assets/bi_cross_filter.png)

1. Click a bar or a slice (2 in the picture). The other bars of that plot fade, the picked one stays, and the other plots (3) show only the rows of that category. Their totals and row counts change with them, and so do KPI cards, tables and matrices.
2. Hold Shift (or Command, or Control) and click more bars to pick several categories. Click a picked bar again to drop it.
3. Click an empty part of the plot, or choose **Clear selection** under **View**, **Interactions** (1 and 4), to see everything again.

The plot you click is never narrowed by its own selection, so its other bars stay in view. A selection belongs to the page you are looking at. It is not saved with the project and it is not an undo step, and adding, moving or removing a plot drops it. It works on plots that group rows by a category, such as bar, column, pie, line and area plots. A number or date column counts as a category.

## Drill into a plot

A drill-down lets one plot show a broad level first and open a single value into a finer one, such as a bank and then the kind of payment made to it.

![The plot with its levels (1), the levels listed (2), Set levels (3), where the plot is drilled to (4) and Drill up (5)](assets/bi_drill.png)

1. Select the plot, then choose **View**, **Interactions**, and under **Drill** add its levels, broadest first. Each level is a column, text, number or date. To drill from a year to a month, add each as a column with the date part you need; **Year and month** gives one level of months that stay in calendar order across years. Choose **Set levels** (3).
2. Click a bar or slice. The plot now shows the next level for the rows of that value, and its title names the value (1). The line under the levels says where you are (4).
3. Choose **Drill up** (5) to go back one level, or **Show all levels** to go back to the first. **Remove levels** makes the plot an ordinary plot again.

At the last level a click selects the bar, as in the section above, and the other plots keep the values chosen above it. Drilling is not saved with the project; the levels are. Changing a plot's levels, or adding, moving or removing plots, returns it to the first level.

A number, a flag or a date can be a category, a drill level or a hover category: it is read as text there, so `2023` is a category like `QR`.

## Turn interactions on or off

**Settings**, **Report** holds switches that are saved with the project and followed by a shared file: whether a click filters the other plots, whether a click drills, whether resting on a bar shows its hover page, whether changing a slicer clears the selection and the drill, and whether a shared report shows the hint line. With a switch off, the command is refused with a message that says where to turn it on.

The hint line is the line of text above the plots of a shared report that reads "Click a bar or slice to filter the other plots." It gives way to the path of a drill or to the picked values while there are any, and returns when they are cleared. Turn **A shared report shows the line "Click a bar or slice to filter the other plots."** off when readers do not need it, as on a report with no plot that a click can filter; the line then stays empty instead. The setting belongs to the project, so every shared file made from it follows it.

## Show another page on hover

A hover page is a second page of the same table that appears beside a bar or slice when the pointer rests on it. It is drawn for the rows of that mark, inside the page's filters.

![The hover page picker (1), the bookmark name (2) and list (3), and the parameter name (4) and list (5)](assets/bi_interactions.png)

1. Make the page you want to show, with plots that use the same table, and give it a name.
2. Select the plot, then choose **View**, **Interactions**, **Hover page** (1). Pick the page and choose **Set hover page**. Choose **None** to remove it.
3. Rest the pointer on a bar or slice. The first plots of the hover page appear next to the pointer.

## Save a view as a bookmark

A bookmark keeps the page as it is now: its filter, slicers, selection and drill position. Under **Bookmarks**, type a name (2) and choose **Save bookmark**. **Open** (3) brings that view back and **×** removes it. Saving under a name that exists replaces it.

## Change values with parameters

A parameter is a named value for the whole project. Under **Parameters**, type a name (4) of letters, numbers and `_`, a value, and choose **Set parameter**. Then write `@name` as the value of a page filter, or of a conditional formatting rule, and every plot follows it. Change the value and the plots follow again. A name that does not exist is refused, and so is a number that is not a number where one is needed. Parameters and bookmarks are saved with the project.

A parameter can also be moved by a reader. Under **Kind**, choose **Number** to give it a range (**From**, **To** and **Step**), shown as a slider, or **Choice** to list options, shown as a list. A number can be used wherever a number is written: the **Multiply by** setting of a plot or card, a card's target, or the ends of a gauge. A choice that lists column names can set the grouping or the value of the selected plot: choose **Group** or **Value** beside the parameter (a plot that has layers or a depth column also offers **Layers** or **Depth**), and the plot is redrawn with the column the reader picks. One plot can then switch between a few measures, or between a few ways of grouping, such as a year, a month or a category. The shared file shows each parameter as a control above the plots of its page, and every choice listed there is kept in the file.

## Put a heading and buttons on a page

Under **Page heading**, type a title for the page. Write a column name in braces, such as `{ProductName}`, and the heading shows the one value of that column the page is showing, or All when it shows several. Under **Page buttons**, type a name, choose the page it opens, and choose **Add button**. Choose a column under **Carry the picked value of** and the page that opens shows only the value picked in that column on this page; the filter appears as a chip above its slicers, and choosing the chip removes it. If the page that opens has a slicer on that column, the slicer shows the value too. Leave the name empty and no button is drawn: the value is carried when the reader opens that page from its tab, so the tabs stay the only navigation. Together with a heading that names the column, this makes a drill-through page. The heading and the buttons are shown in the shared file above the slicers. Renaming a page updates the buttons that open it, and removing a page removes them.

## Where next

- [Save, share and recover](editor-files.md) keeps your pages.

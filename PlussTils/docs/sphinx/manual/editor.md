# PlussBI editor

```{raw} html
<meta name="pluss-doc-kind" content="guide">
```

[Back to PlussTils](../index.md)

The PlussBI editor is a window for working with data without writing code. You load a table, clean it, summarise it, draw plots from it, and lay the plots out on pages. Your work is saved in one project file that you can reopen, share and keep editing. Everything runs on your own computer, and your data does not leave it.

**Applies to:** the PlussBI editor in the `pluss` download.

## Open it

Run this in a terminal. The file is created if it does not exist yet.

```bash
pluss bi sales.pbw
```

The editor opens in your browser. The address in the terminal carries a one-time key, so only that browser window can talk to the editor.

## What you will find in this guide

The pages are ordered by what you are trying to do. Read the first three once, then use the others as you need them.

| Page | Read it when you want to |
|---|---|
| [Tour of the editor](editor-tour.md) | Find your way around the ribbon, the sidebars and the data and page views |
| [The sample data](editor-sample-data.md) | Follow the guide on the same table the pictures use |
| [Projects built in the editor](editor-projects.md) | See complete reports rebuilt from public data, and what each one added |
| [Get started](editor-start.md) | Load a file, draw a first plot and save it |
| [Work with data](editor-data.md) | Inspect, filter, sort, clean, calculate and summarise a table |
| [Formula functions](editor-functions.md) | Look up every function a formula can call |
| [Fit models](editor-models.md) | Fit a regression and add its predictions to a table |
| [Build plots](editor-plots.md) | Choose a plot kind, bind its columns and style it |
| [Pages and layout](editor-pages.md) | Put plots, KPI cards, tables and matrices on a page, and add slicers |
| [Save, share and recover](editor-files.md) | Save, reopen, package, export and recover a project |
| [Concepts](editor-concepts.md) | Understand column kinds, missing values and how steps work |

```{toctree}
:maxdepth: 1
:hidden:

editor-tour
editor-sample-data
editor-projects
editor-start
editor-data
editor-functions
editor-models
editor-plots
editor-pages
editor-files
editor-concepts
```

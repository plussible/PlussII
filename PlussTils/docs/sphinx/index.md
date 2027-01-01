<div id="pluss-landing">
<div class="pluss-hero">
<div class="kicker">Pluss &middot; Utilities</div>
<h1>PlussTils</h1>
<p class="tagline">Optional utilities that make particular Pluss workflows easier. Choose the shelf you need; the families below are peers, not stages of one framework.</p>
<div class="pluss-hero-actions">
<a class="primary" href="api_reference.html">API Reference</a>
</div>
<div class="pluss-hero-include">#include &lt;pluss/tils.h&gt;</div>
</div>

<div class="pluss-section">
<h2>Choose a utility family</h2>
<p class="section-sub">Each family has its own purpose, dependencies, manual, and reference. Using one does not commit an application to the others.</p>
<div class="pluss-package-grid">

<div class="pluss-card">
<span class="card-name">Core</span>
<span class="card-model">Small conveniences</span>
<p class="card-desc">Environment access, typed conversion, output helpers, value checks, compact declarations, and callable dispatch.</p>
<a href="manual/core.html">Read the Core manual</a>
</div>

<div class="pluss-card">
<span class="card-name">Loaders</span>
<span class="card-model">Input and batching</span>
<p class="card-desc">Paths, datasets, samplers, deterministic splits, batching, shuffling, and host-to-platform transfer policy.</p>
<a href="manual/loaders.html">Read the Loader manual</a>
</div>

<div class="pluss-card">
<span class="card-name">PlussView</span>
<span class="card-model">The data and plot window</span>
<p class="card-desc">The window that opens when you call .show() on a DataFrame, Atlas or plot: views, formats, themes, sorting and Save As.</p>
<a href="manual/view.html">Read the PlussView guide</a>
</div>

<div class="pluss-card">
<span class="card-name">PlussBI editor</span>
<span class="card-model">Data and plots without code</span>
<p class="card-desc">Load a table, clean and summarise it, draw plots, and lay them out on pages, in a window that saves everything in one project file.</p>
<a href="manual/editor.html">Read the editor guide</a>
</div>

<div class="pluss-card">
<span class="card-name">Parallel</span>
<span class="card-model">Many pieces of work at once</span>
<p class="card-desc">parfor and parmap loops, background tasks with spawn and next, reproducible seeds per iteration, and one setting for the number of threads.</p>
<a href="manual/tils-parallel.html">Read the parallel guide</a>
</div>

<div class="pluss-card">
<span class="card-name">Command line</span>
<span class="card-model">From source to a running program</span>
<p class="card-desc">Build and run C++ files, check compiler errors, create projects, save reports, diagnose a download, and manage notebook kernels.</p>
<a href="manual/pluss_build/index.html">Build with pluss, from one file to a large project</a> · <a href="manual/tils-cli.html">Learn the pluss commands</a>
</div>

</div>
</div>
</div>

```{toctree}
:maxdepth: 2
:hidden:

api_reference
manual/core
manual/core_seeds
manual/loaders
manual/tils-suppose-let
manual/tils-niche
manual/tils-output
manual/tils-print-options
manual/tils-env
manual/tils-info
manual/tils-settings
manual/tils-cache
manual/tils-datastore
manual/tils-parallel
manual/pluss_build/index
manual/tils-cli
manual/tils-notebook
manual/tils-aux-transmit
manual/tils-aux-translate
manual/tils-aux-scalar-casts
manual/tils-aux-paths
manual/view
manual/editor
```

"""python make_notebook.py cells.py out.ipynb  — cells.py defines CELLS = [str, ...] (a str starting with '#md ' is markdown)."""
import json, sys
ns = {}; exec(open(sys.argv[1]).read(), ns)
cells = []
for c in ns["CELLS"]:
    if c.startswith("#md "):
        cells.append({"cell_type": "markdown", "metadata": {}, "source": c[4:]})
    else:
        cells.append({"cell_type": "code", "execution_count": None, "metadata": {}, "outputs": [], "source": c})
json.dump({"cells": cells, "metadata": {"kernelspec": {"display_name": "pluss", "language": "cpp", "name": "pluss"}, "language_info": {"name": "cpp"}}, "nbformat": 4, "nbformat_minor": 5}, open(sys.argv[2], "w"), indent=1)

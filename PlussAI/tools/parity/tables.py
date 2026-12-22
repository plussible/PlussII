"""Numbers and titles the parity and benchmark reports give their tables.

A report writes `@@TABLE Accuracy: what it shows` on the line before a table; `number_tables` turns each into a bold title
`**Table N. Accuracy: what it shows**`, counting from 1. The word before the colon is `Accuracy` for a table that says whether two
libraries agree and `Performance` for one that says how long a call took, so a reader can tell them apart at a glance.
"""

import re


def number_tables(text):
    count = 0

    def title(match):
        nonlocal count
        count += 1
        return f"**Table {count}. {match.group(1).strip()}**\n"

    return re.sub(r"^@@TABLE (.*)\n?", title, text, flags=re.MULTILINE)

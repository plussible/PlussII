"""Numbers and titles the parity and benchmark reports give their tables.

A report writes `@@TABLE[key] Accuracy: what it shows` on the line before a table and `@@REF[key]` wherever its prose points at that
table. `number_tables` counts the tables from 1, turns each marker into a bold title `**Table N. Accuracy: what it shows**` and each
reference into `Table N`. The word before the colon is `Accuracy` for a table that says whether two libraries agree and `Performance`
for one that says how long a call took. A marker without a key is numbered but cannot be referred to.
"""

import re


def number_tables(text):
    numbers = {}
    for count, match in enumerate(re.finditer(r"^@@TABLE(?:\[(\w+)\])? ", text, flags=re.MULTILINE), 1):
        if match.group(1):
            numbers[match.group(1)] = count
    count = 0

    def title(match):
        nonlocal count
        count += 1
        return f"**Table {count}. {match.group(2).strip()}**\n"

    text = re.sub(r"^@@TABLE(\[\w+\])? (.*)\n?", title, text, flags=re.MULTILINE)
    return re.sub(r"@@REF\[(\w+)\]", lambda m: f"Table {numbers[m.group(1)]}", text)

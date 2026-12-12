#!/usr/bin/env python3
"""Pack the public documentation into one file for the download.

    python3 bundle_docs.py <source root> <output docs.pack>

pluss::tils::doc reads pages from this file when there is no network. Layout, little-endian:

    8 bytes   "PLDOCPK1"
    u32       number of pages
    per page  u16 path length, the path (as in the source tree), u64 offset, u32 packed size, u32 size
    then      each page as a raw DEFLATE stream, at its offset from the start of the file
"""
import struct
import sys
import zlib
import json
import re
from collections import Counter
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import public_docs as pd  # noqa: E402
from ask_discover import discover_series  # noqa: E402


def write_assistant_index(path, rows):
    """Compact, pre-inverted index read directly by the C++ pluss command."""
    postings = {}
    def u16(value):
        return struct.pack('<H', value)
    def field(text):
        raw = text.encode('utf-8')
        if len(raw) > 65535:
            raise ValueError('assistant index field is too long')
        return u16(len(raw)) + raw
    data = bytearray(b'PLASKIDX1' + struct.pack('<I', len(rows)))
    for number, row in enumerate(rows):
        data += field(row['slug']) + field(row['source']) + field(row['title'])
        facts = row['facts'].encode('utf-8')
        data += struct.pack('<I', len(facts)) + facts
        signatures = row['signatures'].encode('utf-8')
        data += struct.pack('<I', len(signatures)) + signatures
        for term, frequency in row['freq'].items():
            postings.setdefault(term, []).append((number, min(frequency, 65535)))
    data += struct.pack('<I', len(postings))
    for term in sorted(postings):
        data += field(term) + struct.pack('<I', len(postings[term]))
        for number, frequency in postings[term]:
            data += struct.pack('<IH', number, frequency)
    if not path.exists() or path.read_bytes() != data:
        path.write_bytes(data)


def assistant_facts(body):
    """Keep a concise signature and description with each indexed page."""
    def section(names):
        found = re.search(r'^## (?:' + names + r')\s*$\n(.*?)(?=^## |\Z)', body, re.M | re.S)
        return found.group(1).strip() if found else ''
    signature = section('Signatures?')
    block = re.search(r'```(?:cpp|c\+\+)?\n(.*?)\n```', signature, re.S)
    lines = [line.strip() for line in block.group(1).splitlines() if line.strip()] if block else []
    overview = section('What It Does|Overview|Description')
    if not overview and block:
        tail = body[body.find(block.group(0)) + len(block.group(0)):]
        overview = re.split(r'^## |\n\s*\n', tail.strip(), maxsplit=1, flags=re.M)[0]
    overview = re.sub(r'\[([^]]+)\]\([^)]*\)', r'\1', overview)
    overview = re.sub(r'\s+', ' ', overview).strip()
    facts = lines[:3]
    if len(lines) > 3:
        facts.append(f'… {len(lines) - 3} more signature lines in the reference')
    if overview:
        facts.append(overview[:480] + ('…' if len(overview) > 480 else ''))
    return '\n'.join(facts)


def assistant_signatures(body):
    section = re.search(r'^## Signatures?\s*$\n(.*?)(?=^## |\Z)', body, re.M | re.S)
    if not section:
        return ''
    return '\n'.join(line.strip() for block in re.findall(r'```(?:cpp|c\+\+)\s*\n(.*?)\n```', section.group(1), re.S)
                     for line in block.splitlines() if line.strip())


def main(source, output):
    source = Path(source).resolve()
    entries = []
    search = []
    examples = []
    for space, folder, path in pd.public_pages(source):
        raw = pd.public_text(path, source).encode("utf-8")
        packer = zlib.compressobj(9, zlib.DEFLATED, -15)
        entries.append((path.relative_to(source).as_posix().encode(), packer.compress(raw) + packer.flush(), len(raw)))
        body = raw.decode("utf-8", errors="replace")
        terms = Counter(re.findall(r"[a-z][a-z0-9_]{2,}", body.lower()))
        common = terms.most_common(160)
        search.append({"slug": pd.slug_for(path, space, folder), "source": path.relative_to(source).as_posix(),
                       "title": pd.title_of(body, path), "terms": " ".join(word for word, _ in common),
                       "freq": {word: count for word, count in common}, "facts": assistant_facts(body),
                       "signatures": assistant_signatures(body)})
        if re.search(r'```cpp\s*\n(?:(?!```)[\s\S])*?int main\s*\(', body):
            examples.append(search[-1])
    head = 8 + 4 + sum(2 + len(name) + 8 + 4 + 4 for name, _, _ in entries)
    index, blobs, offset = bytearray(), bytearray(), head
    for name, packed, size in entries:
        index += struct.pack("<H", len(name)) + name + struct.pack("<QII", offset, len(packed), size)
        blobs += packed
        offset += len(packed)
    out = Path(output)
    out.parent.mkdir(parents=True, exist_ok=True)
    data = b"PLDOCPK1" + struct.pack("<I", len(entries)) + bytes(index) + bytes(blobs)
    if not out.exists() or out.read_bytes() != data:
        out.write_bytes(data)
    search_file = out.with_name("ask-index.json")
    search_data = json.dumps(search, ensure_ascii=False, separators=(",", ":")).encode("utf-8")
    if not search_file.exists() or search_file.read_bytes() != search_data:
        search_file.write_bytes(search_data)
    write_assistant_index(out.with_name('ask-index.bin'), search)
    write_assistant_index(out.with_name('ask-examples.bin'), examples)
    # Candidate rules are a build-time review queue, never active codegen rules.
    candidate_file = out.with_name("ask-rule-candidates.json")
    candidate_data = json.dumps(discover_series(source), indent=2).encode("utf-8") + b"\n"
    if not candidate_file.exists() or candidate_file.read_bytes() != candidate_data:
        candidate_file.write_bytes(candidate_data)
    print(f"docs pack: {len(entries)} pages, {len(data) // 1024} KB")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])

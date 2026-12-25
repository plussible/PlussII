"""Adds the files of a folder to a download's zip, under a folder inside the download's own top folder.

    python add_to_archive.py <zip> <folder inside the download> <folder with the files>
"""
import os
import sys
import zipfile

archive, inside, source = sys.argv[1], sys.argv[2].strip("/"), sys.argv[3]
with zipfile.ZipFile(archive) as existing:
    top = existing.namelist()[0].split("/")[0]
with zipfile.ZipFile(archive, "a", zipfile.ZIP_DEFLATED) as target:
    for name in sorted(os.listdir(source)):
        target.write(os.path.join(source, name), "%s/%s/%s" % (top, inside, name))
        print("added", "%s/%s/%s" % (top, inside, name))

import re
from collections import defaultdict

FILE = "nidtable.c"

with open(FILE, "r") as f:
    lines = f.readlines()

found = defaultdict(list)

# Scan entire NID table
for i, line in enumerate(lines):
    if line.lstrip().startswith("//"):
        continue

    match = re.search(
        r'\{\s*(0x[0-9A-Fa-f]+)\s*,\s*"([^"]+)"\s*,\s*([^}]+)\}',
        line
    )

    if match:
        nid = match.group(1).upper()
        name = match.group(2)
        handler = match.group(3).strip()

        found[nid].append((i, name, handler))

modified = 0

# Process duplicates
for nid, entries in found.items():

    if len(entries) <= 1:
        continue

    print(f"\nDuplicate: {nid}")

    implemented = [
        entry for entry in entries
        if entry[2] != "hle_unimplemented"
    ]

    for i, name, handler in entries:
        print(f"  Line {i + 1}: {name} -> {handler}")

    if implemented:
        for i, name, handler in entries:

            if handler == "hle_unimplemented":
                lines[i] = "// " + lines[i]
                modified += 1

                print(f"  COMMENTED: {name}")

    else:
        print("  No implemented handler found.")

# Save changes
if modified:
    with open(FILE, "w") as f:
        f.writelines(lines)

print(f"\nFinished. Commented out {modified} unimplemented entries.")

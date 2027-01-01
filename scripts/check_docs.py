"""Check local Markdown links, source ranges and the milestone accounting."""
from collections import Counter
from functools import lru_cache
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
DOCS = ROOT / "docs"
errors = []


@lru_cache(maxsize=None)
def anchors(path):
    text = path.read_text(encoding="utf8", errors="replace")
    headings = re.findall(r"^#+ (.*)", text, re.M)
    return len(text.splitlines()), {re.sub(r"[^\w -]", "", title.lower()).replace(" ", "-")
                                   for title in headings}


def links():
    count = 0
    for path in [ROOT/"README.md", ROOT/"CHANGELOG.md", *DOCS.rglob("*.md")]:
        for link in re.findall(r"\]\(([^)]+)\)", path.read_text(encoding="utf8")):
            if ":" in link:
                continue
            count += 1
            name, _, fragment = link.partition("#")
            target = (path.parent / name).resolve() if name else path
            valid = target.is_relative_to(ROOT) and target.exists()
            if valid and fragment:
                lines, titles = anchors(target)
                ranges = re.fullmatch(r"L(\d+)(?:-L?(\d+))?", fragment)
                if ranges:
                    start, end = ranges.groups()
                    valid = 1 <= int(start) <= int(end or start) <= lines
                else:
                    valid = fragment in titles
            if not valid:
                errors.append(f"{path.relative_to(ROOT)} -> {link}")
    print(f"{count} local links")


def tracker():
    lines = (DOCS/"implementation-status.md").read_text(encoding="utf8").splitlines()
    entries = {}
    statuses = ("Planned", "In progress", "Implemented", "Tested", "Verified", "Blocked")
    for line in lines:
        match = re.match(r"\| \[(N?\d+\.\d+)\]", line)
        if not match:
            continue
        key = match[1]
        cells = line.split("|")
        state = cells[3].strip()
        if key in entries or state not in statuses or len(cells) != 6:
            errors.append(f"Invalid or duplicate milestone {key}")
        if state != "Planned" and cells[4].strip() in ("", "—"):
            errors.append(f"Missing evidence for {key}")
        entries[key] = state
    for scope, nav in (("[NAV and BSP]", True), ("[NPC]", False), ("Total", None)):
        keys = [key for key in entries if nav is None or key.startswith("N") == nav]
        counts = Counter(entries[key] for key in keys)
        actual = [len({key.split(".")[0] for key in keys}), len(keys), *(counts[s] for s in statuses)]
        row = next(line for line in lines if line.startswith("| "+scope))
        if actual != [int(n) for n in row.split("|")[2:-1]]:
            errors.append(f"{scope} expected {actual}")
    print(f"{len(entries)} milestones {dict(Counter(entries.values()))}")


links()
tracker()
if errors:
    print("\n".join(errors), file=sys.stderr)
    sys.exit(1)

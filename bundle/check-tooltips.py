#!/usr/bin/env python3
"""Lists a plug-in's tooltips and flags the ones that read like a manual (docs/SAMMYJ_PLUGIN_STANDARDS.md,
section 8, "Tooltips").

    python3 bundle/check-tooltips.py <source folder> [--limit 90] [--all]

Run once before a plug-in's first release, and again after a large change to its window. It reads the C++
sources under the folder, takes every piece of quoted text passed to a tooltip (setTooltip, setHelpText,
SettableTooltipClient's text, a `tip`/`tooltip` argument or field), and prints the ones that are too long, run
to more than two sentences, or use words that belong in the manual. Exit code 1 if any is flagged, 0 if not.

It reads text, not the running plug-in: a tooltip built at run time is seen only as its quoted pieces, so read
the flagged lines yourself, and check that what a shortened tooltip dropped is in the manual.
"""
import argparse
import pathlib
import re
import sys

# A call or name that takes tooltip text, then everything up to the end of the statement.
STARTS = re.compile(r"(setTooltip|setHelpText|setDescription|[Tt]ooltip\w*|\b[Tt]ip\w*)\s*(\(|=|\{|:)")
STRING = re.compile(r'"((?:[^"\\]|\\.)*)"')
# Words that mark how-to, conditions and method: the manual's job.
MANUAL_WORDS = [
    r"\bdrag\b", r"\bdouble-click", r"\bright-click", r"\bclick to\b", r"\bshift\b", r"\bcmd\b", r"\bctrl\b",
    r"\balt\b", r"\bfor example\b", r"\be\.g\.", r"\bnote that\b", r"\bunless\b", r"\bexcept\b", r"\bbecause\b",
    r"\bin other words\b", r"\bthis means\b", r"\bFFT\b", r"\balgorithm\b", r"\binternally\b",
]
# Version history and branding never go in a tooltip.
BANNED = [r"\bnew\b", r"\bnow\b", r"\bclassic\b", r"\btoday\b", r"\bpreviously\b", r"\bv?\d+\.\d+\.\d+\b"]


def unescape(text):
    return text.replace('\\"', '"').replace("\\n", " ").replace("\\t", " ").replace("\\\\", "\\")


def tooltips(path):
    """(line number, text) for each tooltip in the file; adjacent quoted pieces are one text."""
    source = path.read_text(encoding="utf-8", errors="replace")
    found = []
    for match in STARTS.finditer(source):
        end = source.find(";", match.end())
        statement = source[match.end(): end if end != -1 else match.end() + 2000]
        pieces = [unescape(s) for s in STRING.findall(statement)]
        text = " ".join("".join(pieces).split())
        if len(text) >= 12 and " " in text:          # skips ids, names and single words
            found.append((source.count("\n", 0, match.start()) + 1, text))
    return found


def problems(text, limit):
    out = []
    if len(text) > limit:
        out.append(f"{len(text)} characters (limit {limit})")
    sentences = [s for s in re.split(r"(?<=[.!?])\s+", text) if s.strip()]
    if len(sentences) > 2:
        out.append(f"{len(sentences)} sentences (two at most)")
    words = [w for w in MANUAL_WORDS if re.search(w, text, re.IGNORECASE)]
    if words:
        out.append("belongs in the manual: " + ", ".join(w.replace(r"\b", "").replace("\\", "") for w in words))
    banned = [w for w in BANNED if re.search(w, text, re.IGNORECASE)]
    if banned:
        out.append("version history or 'new/now': " + ", ".join(w.replace(r"\b", "").replace("\\", "") for w in banned))
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("folder")
    parser.add_argument("--limit", type=int, default=90)
    parser.add_argument("--all", action="store_true", help="print every tooltip, not only the flagged ones")
    args = parser.parse_args()

    root = pathlib.Path(args.folder)
    files = sorted(p for p in root.rglob("*") if p.suffix in {".cpp", ".h", ".hpp", ".mm"})
    total = flagged = 0
    seen = set()
    for path in files:
        for line, text in tooltips(path):
            if (path, text) in seen:
                continue
            seen.add((path, text))
            total += 1
            why = problems(text, args.limit)
            if why:
                flagged += 1
            if why or args.all:
                print(f"{path.relative_to(root)}:{line}: {text}")
                for w in why:
                    print(f"    - {w}")
    print(f"{total} tooltips, {flagged} flagged")
    return 1 if flagged else 0


if __name__ == "__main__":
    sys.exit(main())

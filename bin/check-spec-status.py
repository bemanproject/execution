#!/usr/bin/env python3
# bin/check-spec-status.py
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
"""Compare docs/implementation-status.md with the C++ working draft.

The document records the draft commit it was last checked against (the
"baseline"). This script reads the LaTeX sources of the draft and reports

- problems in the document: missing or unknown sections, names from the header
  synopses which aren't mentioned, bad paragraph numbers, and dead links
- what changed in the draft since the baseline: commits, sections with changed
  wording, added/removed names, and paragraphs which moved

A changed section means that its status needs another review: this script can't
tell whether the implementation still matches the wording. Once everything is
dealt with, use --set-baseline to record the new draft commit.

Exit status: 0 if there is nothing to do, 1 if there are findings, 2 on errors.
"""

import argparse
import difflib
import html
import json
import re
import ssl
import sys
import urllib.error
import urllib.parse
import urllib.request
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
STATUS = ROOT / "docs" / "implementation-status.md"
REPO = "cplusplus/draft"
RAW = f"https://raw.githubusercontent.com/{REPO}"
API = f"https://api.github.com/repos/{REPO}"
WG21 = "https://wg21.link/"
BLOB = "https://github.com/bemanproject/execution/blob/main/"

# The parts of the draft covered: file -> top-level section (None: entire file)
SOURCES = {"exec.tex": None, "threads.tex": "thread.stoptoken"}
SYNOPSES = ("execution.syn", "thread.stoptoken.syn")

BASELINE = re.compile(
    r"\[cplusplus/draft@[0-9a-f]+\]\(https://github\.com/cplusplus/draft/commit/"
    r"([0-9a-f]{40})\) \((\d{4}-\d\d-\d\d)\)"
)
NAME_MACRO = re.compile(
    r"\\(?:def)?(?:lib|expos)(?:id|concept|global|member)(?:nc|x)?\{([^{}]*)\}"
)


def ssl_context():
    context = ssl.create_default_context()
    system_bundle = Path("/etc/ssl/cert.pem")
    # some Python installations on macOS come without any CA certificates
    if not context.cert_store_stats()["x509_ca"] and system_bundle.exists():
        context.load_verify_locations(system_bundle)
    return context


SSL_CONTEXT = ssl_context()


def open_url(url, method="GET"):
    request = urllib.request.Request(
        url, method=method, headers={"User-Agent": "spec-status-check"}
    )
    return urllib.request.urlopen(request, timeout=60, context=SSL_CONTEXT)


def fetch(url):
    with open_url(url) as response:
        return response.read().decode("utf-8")


class Section:
    def __init__(self, title, source):
        self.title = title
        self.source = source
        self.raw = []
        # paragraphs[0] is whatever comes before the first numbered paragraph
        self.paragraphs = [""]

    def add(self, line):
        self.raw.append(line)
        if line.strip().startswith("\\pnum"):
            self.paragraphs.append("")
        else:
            self.paragraphs[-1] += line

    def finish(self):
        self.paragraphs = [normalize(text) for text in self.paragraphs]

    def names(self):
        return set(NAME_MACRO.findall("".join(self.raw)))


def normalize(text):
    """Reduce LaTeX to something where markup-only changes don't matter."""
    text = re.sub(r"(?<!\\)%.*", "", text)
    text = re.sub(
        r"\\(?:indexlibrary|index)\w*(?:\{(?:[^{}]|\{[^{}]*\})*\})+", "", text
    )
    text = re.sub(r"\\[a-zA-Z]+|\\.|[@{}$~]", " ", text)
    return " ".join(text.split())


def parse(text, source, top):
    """Return the sections of interest by label, in document order."""
    sections = {}
    current = None
    active = top is None
    top_level = 0
    for line in text.splitlines(keepends=True):
        heading = re.match(r"\\rSec(\d)\[([^\]]+)\]\{(.*)\}", line)
        if heading:
            level, label = int(heading[1]), heading[2]
            if label == top:
                active, top_level = True, level
            elif top is not None and level <= top_level:
                active = False
            current = Section(heading[3], source) if active else None
            if current:
                sections[label] = current
        elif current:
            current.add(line)
    if not sections:
        raise ValueError(f"no sections of interest found in {source}")
    for section in sections.values():
        section.finish()
    return sections


def load_draft(ref):
    def load(item):
        name, top = item
        return parse(fetch(f"{RAW}/{ref}/source/{name}"), name, top)

    with ThreadPoolExecutor() as pool:
        parts = list(pool.map(load, SOURCES.items()))
    return {label: section for part in parts for label, section in part.items()}


def synopsis_names(section):
    """Extract the names declared in a header synopsis."""
    names = []
    code = re.findall(
        r"\\begin\{codeblock\}(.*?)\\end\{codeblock\}", "".join(section.raw), re.S
    )
    for line in "\n".join(code).splitlines():
        if "\\libmember" in line:
            continue
        line = re.sub(r"@?" + NAME_MACRO.pattern + r"@?", r"\1", line)
        line = re.sub(r"//.*", "", line)
        for pattern in (
            r"\b(?:class|struct|concept)\s+([\w-]+)\s*(?:[;:{]|=\s|$)",
            r"\benum class\s+(\w+)",
            r"^\s*using\s+([\w-]+)\s*=",
            r"^\s*(?:inline )?constexpr\s[^=({]*?([\w-]+)\s*(?:\{|=|$)",
            r"^\s*[\w:<>]+(?:\s[\w:<>()]+)*\s(\w+)\([^=]*$",
        ):
            match = re.search(pattern, line)
            # template parameters with a default look similar: skip them
            if match and not re.search(r"class \w+ = .*[,>]\s*$", line):
                names.append(match[1])
                break
    return list(dict.fromkeys(names))


def plain(markdown):
    """Strip HTML tags, entities, and link targets."""
    text = re.sub(r"\]\([^)]*\)", "]", markdown)
    return html.unescape(re.sub(r"</?\w+[^<>]*>", "", text))


def canonical(name):
    return re.sub(r"[-_]+", "-", name).lower()


class Document:
    def __init__(self, path):
        self.text = path.read_text(encoding="utf-8")
        baseline = BASELINE.search(self.text)
        self.baseline, self.date = baseline.groups() if baseline else (None, None)
        self.sections = re.findall(
            r"^#+ .*?\[([a-z0-9.]+)\]\(" + re.escape(WG21), self.text, re.M
        )
        self.words = {
            canonical(word) for word in re.findall(r"[\w-]+", plain(self.text))
        }
        # (line number, link text, target, paragraph)
        self.references = [
            (number, text, target, paragraph)
            for number, line in enumerate(self.text.splitlines(), 1)
            for text, target, paragraph in re.findall(
                r"\[([^\]]*)\]\("
                + re.escape(WG21)
                + r"([\w.]+)(?:#(\d+)(?:\.\d+)*)?\)",
                line,
            )
        ]

    def mentions(self, name):
        name = canonical(name)
        # foo_t is the type of the object foo: mentioning foo is sufficient
        return name in self.words or name.removesuffix("-t") in self.words


def link_exists(label):
    try:
        with open_url(WG21 + label, "HEAD"):
            return True
    except urllib.error.HTTPError as error:
        if error.code == 404:
            return False
        raise


def check_document(doc, draft):
    """Findings which don't depend on the baseline."""
    findings = []
    for label, section in draft.items():
        if label not in doc.sections:
            findings.append(f"section missing: [{label}] {section.title}")
    for label in doc.sections:
        if label not in draft:
            findings.append(f"section not in the draft: [{label}]")
        if doc.sections.count(label) > 1:
            findings.append(f"section listed repeatedly: [{label}]")
    for label in SYNOPSES:
        if label not in draft:
            findings.append(f"synopsis not in the draft: [{label}]")
            continue
        for name in synopsis_names(draft[label]):
            if not doc.mentions(name):
                findings.append(f"name from [{label}] missing: {name}")

    unknown = {target for _, _, target, _ in doc.references if target not in draft}
    with ThreadPoolExecutor(8) as pool:
        exists = dict(zip(sorted(unknown), pool.map(link_exists, sorted(unknown))))
    for number, text, target, paragraph in doc.references:
        if target in unknown:
            if not exists[target]:
                findings.append(f"line {number}: dead link: {WG21}{target}")
        elif paragraph:
            count = len(draft[target].paragraphs) - 1
            if int(paragraph) > count:
                findings.append(
                    f"line {number}: [{target}] has no p{paragraph} (last: p{count})"
                )
        named = re.fullmatch(r"([a-z][\w.]*\.[\w.]+)(?: p(\d+)[\d.]*)?", text)
        if named and (
            named[1] != target or (named[2] and paragraph and named[2] != paragraph)
        ):
            findings.append(
                f"line {number}: text '{text}' doesn't match "
                f"link {target}{'#' + paragraph if paragraph else ''}"
            )

    for path in sorted(set(re.findall(re.escape(BLOB) + r"([^)#\s]+)", doc.text))):
        if not (ROOT / path).exists():
            findings.append(f"link to missing file: {path}")
    return findings


def find_paragraph(text, paragraphs, expected):
    """Find the paragraph best matching text, preferring the expected position."""
    if expected < len(paragraphs) and paragraphs[expected] == text:
        return expected
    if text in paragraphs:
        return paragraphs.index(text)
    best, best_ratio = None, 0.6
    for index, candidate in enumerate(paragraphs):
        ratio = difflib.SequenceMatcher(None, text, candidate, False).ratio()
        if ratio > best_ratio or (ratio == best_ratio and index == expected):
            best, best_ratio = index, ratio
    return best


def check_changes(doc, old, new):
    """Compare the baseline draft with the current draft."""
    findings = []
    for label in sorted(old.keys() - new.keys()):
        findings.append(f"section removed: [{label}]")
    for label in sorted(new.keys() - old.keys()):
        findings.append(f"section added: [{label}] {new[label].title}")

    changed = [
        label
        for label in new
        if label in old and old[label].paragraphs != new[label].paragraphs
    ]
    for label in changed:
        details = []
        added = sorted(new[label].names() - old[label].names())
        removed = sorted(old[label].names() - new[label].names())
        if added:
            details.append("new names: " + ", ".join(added))
        if removed:
            details.append("names gone: " + ", ".join(removed))
        suffix = f" ({'; '.join(details)})" if details else ""
        findings.append(f"wording changed, review again: [{label}]{suffix}")

    for number, _, target, paragraph in doc.references:
        if not paragraph or target not in changed:
            continue
        position = int(paragraph)
        before, after = old[target].paragraphs, new[target].paragraphs
        if position >= len(before):
            continue
        found = find_paragraph(before[position], after, position)
        if found is None:
            findings.append(
                f"line {number}: [{target}] p{position} was rewritten or removed"
            )
        elif found != position:
            findings.append(
                f"line {number}: [{target}] p{position} probably is p{found} now"
            )
    return findings, changed


def commits_since(baseline, ref, name):
    """List the commits changing a source file since the baseline."""
    commits = []
    for page in range(1, 11):
        query = urllib.parse.urlencode(
            {"path": f"source/{name}", "sha": ref, "per_page": 100, "page": page}
            | {"since": baseline["commit"]["committer"]["date"]}
        )
        batch = json.loads(fetch(f"{API}/commits?{query}"))
        commits += [commit for commit in batch if commit["sha"] != baseline["sha"]]
        if len(batch) < 100:
            break
    return [
        f"{commit['commit']['committer']['date'][:10]} {commit['sha'][:8]} "
        f"{commit['commit']['message'].splitlines()[0]}"
        for commit in commits
    ]


def report(title, findings):
    print(f"\n{title}: {len(findings) or 'none'}")
    for finding in findings:
        print(f"  - {finding}")


def main():
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument(
        "--ref", default="main", help="draft branch/commit to compare with"
    )
    parser.add_argument(
        "--baseline", help="use this draft commit instead of the recorded one"
    )
    parser.add_argument(
        "--status", type=Path, default=STATUS, help="the status document to check"
    )
    parser.add_argument(
        "--set-baseline",
        action="store_true",
        help="record the commit for --ref as the new baseline",
    )
    args = parser.parse_args()

    doc = Document(args.status)
    head = json.loads(fetch(f"{API}/commits/{args.ref}"))
    head_sha, head_date = head["sha"], head["commit"]["committer"]["date"][:10]
    draft = load_draft(head_sha)
    print(f"draft:    {head_sha} ({head_date})")

    findings = check_document(doc, draft)
    baseline_ref = args.baseline or doc.baseline
    if baseline_ref is None:
        findings.append("no baseline recorded")
        print("baseline: none")
        report("Problems in the document", findings)
    else:
        baseline = json.loads(fetch(f"{API}/commits/{baseline_ref}"))
        date = baseline["commit"]["committer"]["date"][:10]
        print(f"baseline: {baseline['sha']} ({date})")
        report("Problems in the document", findings)
        old = load_draft(baseline["sha"])
        changes, changed = check_changes(doc, old, draft)
        report("Draft changes since the baseline", changes)
        if changes:
            for name, top in SOURCES.items():
                # most commits to a partially covered file aren't of interest
                if top is None or any(draft[label].source == name for label in changed):
                    report(
                        f"Commits to {name}",
                        commits_since(baseline, head_sha, name),
                    )
        findings += changes

    if args.set_baseline:
        if doc.baseline is None:
            print("\nerror: there is no baseline to replace", file=sys.stderr)
            return 2
        link = (
            f"[cplusplus/draft@{head_sha[:8]}]"
            f"(https://github.com/{REPO}/commit/{head_sha}) ({head_date})"
        )
        args.status.write_text(
            BASELINE.sub(lambda _: link, doc.text, count=1), encoding="utf-8"
        )
        print(f"\nrecorded {head_sha[:8]} ({head_date}) as the new baseline")
    return 1 if findings else 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError) as error:
        print(f"error: {error}", file=sys.stderr)
        sys.exit(2)

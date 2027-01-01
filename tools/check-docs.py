"""Check the quickstart translations using only the Python standard library."""
import hashlib
import re
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HOME = ROOT / "README.md"
DOCS = ROOT / "docs"
INDEX = DOCS / "languages.md"
errors = []


def read(page):
    return page.read_text(encoding="utf-8")


def links(page):
    """Compare inline link and image destinations, regardless of relative depth."""
    destinations = Counter()
    for url in re.findall(r"\]\(([^)]+)\)", read(page)):
        if url.startswith(("https://", "http://", "#")):
            destinations[url] += 1
            continue
        target = (page.parent / url.partition("#")[0]).resolve()
        if not target.exists():
            errors.append(f"{page.relative_to(ROOT)} has a broken link to {url}")
        destinations[target] += 1
    return destinations


def navigation(page, text, destinations, languages):
    """Keep every language switch and contents link usable from this page."""
    for target in languages:
        if destinations[target] != 1:
            errors.append(f"{page.relative_to(ROOT)} needs one direct link to {target.relative_to(ROOT)}")

    jumps = re.findall(r"\]\(#([^)]+)\)", text)
    anchors = re.findall(r'^<a name="([^"]+)"></a>$', text, re.M)
    sections = re.findall(r'^<a name="([^"]+)"></a>\s*\n## ', text, re.M)
    headings = re.findall(r"^## ", text, re.M)
    if not jumps or jumps != anchors or len(set(anchors)) != len(anchors):
        errors.append(f"{page.relative_to(ROOT)} contents must link to each unique anchor in order")
    if anchors != sections or len(sections) != len(headings):
        errors.append(f"{page.relative_to(ROOT)} needs one anchor immediately before each section heading")


def samples(text):
    # Preserve shell block order. Inline examples can move with word order.
    blocks = re.findall(r"^```[^\n]*\n[\s\S]*?^```$", text, re.M)
    prose = re.sub(r"^```[^\n]*\n[\s\S]*?^```$", "", text, flags=re.M)
    return blocks, Counter(re.findall(r"`([^`\n]+)`", prose))


source = read(HOME)
digest = hashlib.sha256(source.encode("utf-8")).hexdigest()
stamp = f"<!-- README.md sha256 {digest} -->"
expected = links(HOME)
index = links(INDEX)
pages = sorted(DOCS.glob("*/README.md"))
languages = [HOME, *pages]
navigation(HOME, source, expected, languages)
if not pages or not index[HOME]:
    errors.append("The language index needs English and at least one translation.")
for page in pages:
    text = read(page)
    destinations = links(page)
    navigation(page, text, destinations, languages)
    issues = []
    if index[page] != 1:
        issues.append("expected one entry in docs/languages.md")
    if destinations != expected:
        issues.append("link or image destinations differ from English")
    if samples(text) != samples(source):
        issues.append("code examples differ from English")
    for token in re.findall(r"(?:macOS|Blood|Qt) [\d.]+\+?", source):
        if token not in text:
            issues.append(f"missing {token}")
    if not text.rstrip().endswith(stamp):
        issues.append("review changes to the English source before updating the fingerprint")
    errors.extend(f"{page.relative_to(ROOT)} — {issue}" for issue in issues)

for name in ("GUIDE.md", "ROADMAP.md", "docs/platforms.md", "docs/phase11.md", "showcase/BETA.md"):
    links(ROOT / name)
print(stamp)
if errors:
    raise SystemExit("\n".join(errors))
print(f"Checked {len(pages)} translated quickstarts against the English README.")

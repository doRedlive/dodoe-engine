"""Check the component catalog, local links, fences and discoverability in Dodoe docs."""
from collections import defaultdict
from pathlib import Path
import re
from urllib.parse import unquote

if __package__:
    from . import generate_component_docs
else:
    import generate_component_docs

ROOT = Path(__file__).resolve().parents[1]
HOME = ROOT / "docs/README.md"
LINK = re.compile(r"\[[^\]\n]*\]\(([^()\s]+)\)")
FENCE = re.compile(r"^\s*(`{3,}|~{3,})")


def main() -> int:
    catalog_status = generate_component_docs.main(["--check"])
    pages = set((ROOT / "docs").rglob("*.md"))
    headings = defaultdict(set)
    edges = defaultdict(set)
    links = []
    errors = []
    for page in sorted(pages | {ROOT / "README.md"}):
        fence = ""
        for number, line in enumerate(page.read_text(encoding="utf-8-sig").splitlines(), 1):
            where = f"{page.relative_to(ROOT)}:{number}"
            if fence:
                if line.strip().startswith(fence) and not line.strip().strip(fence[0]):
                    fence = ""
                continue
            marker = FENCE.match(line)
            if marker:
                fence = marker[1]
                opening = where
                continue
            if title := re.match(r"^#{1,6}\s+(.+)", line):
                headings[page].add(re.sub(r"[^\w -]", "", title[1].lower()).strip().replace(" ", "-"))
            for url in LINK.findall(re.sub(r"`[^`]*`", "", line)):
                if url.startswith(("https://", "http://", "mailto:")):
                    continue
                links.append((page, where, url))
        if fence:
            errors.append(f"{opening}: unclosed fence")

    for page, where, url in links:
        path, _, anchor = url.partition("#")
        target = (page.parent / unquote(path)).resolve() if path else page
        if not target.is_relative_to(ROOT) or not target.exists():
            errors.append(f"{where}: invalid local target {url}")
        elif target in headings or target in pages:
            edges[page].add(target)
            if anchor and unquote(anchor) not in headings[target]:
                errors.append(f"{where}: missing heading {url}")

    seen = set()
    pending = [HOME]
    while pending:
        page = pending.pop()
        if page not in seen:
            seen.add(page)
            pending.extend(edges[page] - seen)
    for page in sorted(pages - seen):
        errors.append(f"{page.relative_to(ROOT)}: unreachable from docs/README.md")
    for error in errors:
        print(error)
    print(f"{len(pages)} docs, {len(links)} local links, {len(errors)} errors")
    return int(bool(errors) or catalog_status)


if __name__ == "__main__":
    raise SystemExit(main())

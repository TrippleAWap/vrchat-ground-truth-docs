#!/usr/bin/env python3
"""Count how well each header is backed by evidence and write the table into README.md.

Usage: python tools/coverage.py          rewrite the block between the coverage markers
       python tools/coverage.py --check  exit 1 if that block is stale
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
FORMATS = ROOT / "docs" / "formats"
README = ROOT / "README.md"
BEGIN, END = "<!-- coverage:begin (tools/coverage.py) -->", "<!-- coverage:end -->"


def read(path):
    return path.read_text(encoding="utf-8")


def protocol_rows():
    for path in sorted(FORMATS.glob("*.hpp")):
        if path.name == "vrchat-api.hpp":
            continue
        text = read(path)
        yield (path.name,
               len(re.findall(r"^(?:struct|union|enum class) \w+", text, re.M)),
               len(re.findall(r"\[seen:\d+\]", text)),
               len(re.findall(r"\[uncertain\]", text)),
               len(re.findall(r"\bTODO\b", text)))


def rest_counts():
    total = named = listed = client = 0
    for path in sorted((FORMATS / "vrchat-api").glob("*.hpp")):
        text = read(path)
        total += len(re.findall(r"^using \w+Response = std::variant<", text, re.M)) if path.name != "schemas.hpp" else 0
        client += len(re.findall(r"^// Client: ", text, re.M))
        for line in re.findall(r"^// Capture: .*", text, re.M):
            if "[seen:" in line:
                named += 1
            else:
                listed += 1
    return total, named, listed, client


def block():
    total, named, listed, client = rest_counts()
    out = [BEGIN,
           "| Header | Types | `[seen:N]` | `[uncertain]` | `TODO` |",
           "| --- | ---: | ---: | ---: | ---: |"]
    out += ["| `%s` | %d | %d | %d | %d |" % row for row in protocol_rows()]
    out += ["",
            f"REST API: {total} operations. {client} have the function that requests them in the game "
            f"client's binary, {named} name the capture they were seen in and {listed} were listed as "
            f"observed without a surviving capture record (these groups overlap). The rest come only from "
            f"the community OpenAPI spec.",
            END]
    return "\n".join(out)


def main():
    text = read(README)
    start, end = text.index(BEGIN), text.index(END) + len(END)
    new = text[:start] + block() + text[end:]
    if "--check" in sys.argv[1:]:
        if new != text:
            print("README.md coverage table is stale: run python tools/coverage.py")
            return 1
        return 0
    README.write_text(new, encoding="utf-8", newline="\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())

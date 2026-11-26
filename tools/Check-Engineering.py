"""Check the mechanical first-party subset of docs/ENGINEERING.md."""

from pathlib import Path
import re
import sys


def main():
    root = Path(__file__).resolve().parents[1]
    directories = (root / "src", root / "tests", root / "tools")
    files = sorted(
        path
        for directory in directories
        for path in directory.rglob("*")
        if path.suffix in (".cpp", ".h")
    )
    failures = []
    for path in files:
        relative = path.relative_to(root)
        data = path.read_bytes()
        try:
            text = data.decode("utf-8")
        except UnicodeDecodeError:
            failures.append(f"{relative}: source must be UTF-8")
            continue
        if data.startswith(b"\xef\xbb\xbf"):
            failures.append(f"{relative}: remove UTF-8 BOM")
        if b"\r" in data or b"\t" in data:
            failures.append(f"{relative}: use LF and spaces")
        if path.suffix == ".h" and "src" == relative.parts[0]:
            code_start = "\n".join(
                line for line in text.splitlines() if not line.startswith("//")
            ).lstrip()
            if not code_start.startswith("#ifndef FOLIMERE_"):
                failures.append(f"{relative}: missing project include guard")
        # These expressions check source tokens, not comments or string literals.
        tokens = re.sub(
            r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'',
            "",
            text,
            flags=re.DOTALL,
        )
        if re.search(r"\b(dynamic_cast|typeid)\b", tokens):
            failures.append(f"{relative}: use Qt metaobject type checks")
        if re.search(r"\b(system|popen|sprintf|strcpy|strcat|gets)\s*\(", tokens):
            failures.append(f"{relative}: unsafe process/buffer API")
        if path.suffix == ".h" and re.search(r"\busing\s+namespace\b", tokens):
            failures.append(f"{relative}: namespace directive in header")
    if failures:
        print("\n".join(failures))
        return 1
    print(f"Engineering checks passed for {len(files)} first-party C++ files.")
    return 0


if __name__ == "__main__":
    sys.exit(main())

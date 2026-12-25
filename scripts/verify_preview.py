"""Verify a SHA-256 manifest against files under an explicitly selected root."""
import argparse
import hashlib
from pathlib import Path, PurePosixPath
import re
import sys

LINE = re.compile(r"^([0-9a-fA-F]{64})  (.+)$")


def read_manifest(path):
    entries = {}
    for number, line in enumerate(Path(path).read_text(encoding="utf-8-sig").splitlines(), 1):
        match = LINE.fullmatch(line)
        if not match:
            raise ValueError(f"Invalid manifest line {number}")
        digest, name = match.groups()
        posix_path = PurePosixPath(name)
        if ("\\" in name or ":" in name or posix_path.is_absolute()
                or ".." in posix_path.parts or "." in posix_path.parts
                or not posix_path.parts or str(posix_path) != name):
            raise ValueError(f"Unsafe manifest path: {name}")
        key = name.casefold()
        if key in entries:
            raise ValueError(f"Duplicate manifest path: {name}")
        entries[key] = (name, digest.lower())
    if not entries:
        raise ValueError("Empty manifest")
    return list(entries.values())


def verify(manifest, root):
    entries = read_manifest(manifest)
    root = Path(root).resolve()
    failures = []
    for name, expected in entries:
        file = (root / name).resolve()
        if not file.is_relative_to(root) or not file.is_file():
            failures.append(f"Missing or unsafe: {name}")
            continue
        digest = hashlib.sha256()
        with file.open("rb") as stream:
            for block in iter(lambda: stream.read(1024 * 1024), b""):
                digest.update(block)
        if digest.hexdigest() != expected:
            failures.append(f"Checksum mismatch: {name}")
    return len(entries), failures


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path)
    parser.add_argument("root", type=Path)
    args = parser.parse_args()
    try:
        count, failures = verify(args.manifest, args.root)
    except (ValueError, OSError) as exc:
        print(f"Verification error: {exc}", file=sys.stderr)
        return 2
    for failure in failures:
        print(failure, file=sys.stderr)
    print(f"{count - len(failures)}/{count} files verified")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())

import argparse
import hashlib
import os
from pathlib import Path
import re
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src" / "pilot"
BUNDLE = "carnival_pilot.lua"


def assemble(source: Path) -> bytes:
    base = source.resolve(strict=True)
    manifest = base / "manifest.txt"
    if base != source.absolute() or manifest.resolve(strict=True) != manifest:
        raise ValueError("Redirected source tree or manifest")
    paths = manifest.read_text(encoding="utf-8").splitlines()
    if not paths or len(set(paths)) != len(paths):
        raise ValueError("Empty or duplicate manifest entry")
    for name in paths:
        if not re.fullmatch(r"(?:[a-z0-9_]+/)+[a-z0-9_]+\.lua\.inc", name):
            raise ValueError(f"Invalid source path {name!r}")
        if (base / name).resolve(strict=True) != base / name:
            raise ValueError(f"Redirected source {name!r}")
    files = {p.relative_to(base).as_posix() for p in base.rglob("*.lua.inc")}
    if files != set(paths):
        raise ValueError(f"Source/manifest mismatch {sorted(files ^ set(paths))}")
    out = bytearray()
    for name in paths:
        data = (base / name).read_bytes().replace(b"\r\n", b"\n")
        data.decode("utf-8")
        if not data or data.startswith(b"\xef\xbb\xbf") or b"\r" in data or b"\0" in data:
            raise ValueError(f"Invalid text in {name}")
        if out and not out.endswith(b"\n"):
            raise ValueError(f"Missing newline before {name}")
        out.extend(data)
    return bytes(out).removesuffix(b"\n").replace(b"\n", b"\r\n")


def main() -> None:
    cli = argparse.ArgumentParser()
    cli.add_argument("--check", action="store_true", help="Compare with pilot/ without writing")
    args = cli.parse_args()
    result = assemble(SOURCE)
    head = re.match(rb'\r\nlocal DC_VERSION = "(\d+(?:\.\d+){2,3})"\r\n', result)
    version = head[1].decode("ascii") if head else ""
    if not version or args.check and version != (ROOT / "pilot/latest.txt").read_text(encoding="utf-8").strip():
        raise SystemExit("Version mismatch")
    if not result.endswith(b"return suite"):
        raise SystemExit("Incomplete bundle")
    if args.check:
        if result != (ROOT / "pilot" / BUNDLE).read_bytes():
            raise SystemExit("Bundled Lua differs from pilot/")
    else:
        target = ROOT / "dist" / BUNDLE
        target.parent.mkdir(exist_ok=True)
        if target.parent.resolve(strict=True) != target.parent:
            raise SystemExit("Redirected output directory")
        with tempfile.NamedTemporaryFile(dir=target.parent, delete=False) as f:
            temp = Path(f.name)
            try:
                f.write(result)
                f.close()
                os.replace(temp, target)
            finally:
                temp.unlink(missing_ok=True)
    print(version, len(result), hashlib.sha256(result).hexdigest())


if __name__ == "__main__":
    main()

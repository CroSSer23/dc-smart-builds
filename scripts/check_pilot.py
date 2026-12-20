from pathlib import Path
import subprocess
import sys

from lupa.lua55 import LuaError, LuaRuntime


ROOT = Path(__file__).resolve().parents[1]
TESTS = ROOT / "tests"


def run_python(script: Path, argument: str | Path) -> None:
    print(script.name, flush=True)
    subprocess.run([sys.executable, "-B", script, argument], cwd=ROOT, check=True)


def check_bundle(bundle: Path) -> None:
    LuaRuntime().compile(bundle.read_bytes(), name=bundle.name, mode="t")
    failed = []
    for name in ("test_pilot_autoreport.py", "test_pilot_local2.py"):
        try:
            run_python(TESTS / name, bundle)
        except subprocess.CalledProcessError:
            failed.append(name)
    tests = sorted(TESTS.glob("*.lua"))
    if len(tests) < 6:
        raise SystemExit(f"Expected at least 6 Lua tests, found {len(tests)}")
    for test in tests:
        print(test.name, flush=True)
        lua = LuaRuntime()
        lua.globals().arg = lua.table_from([str(bundle)])
        try:
            lua.execute(test.read_bytes(), name=test.name, mode="t")
        except LuaError as error:
            print(error, file=sys.stderr, flush=True)
            failed.append(test.name)
    if failed:
        raise SystemExit("Failed: " + ", ".join(failed))
    print(f"Pilot OK (2 Python, {len(tests)} Lua)")


if __name__ == "__main__":
    try:
        run_python(ROOT / "scripts/build_pilot.py", "--check")
    except subprocess.CalledProcessError as error:
        raise SystemExit(error.returncode) from None
    check_bundle(ROOT / "pilot/carnival_pilot.lua")

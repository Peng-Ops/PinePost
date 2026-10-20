"""Compile and run every paired example; compare the full semantic traces."""
import json
from contextlib import nullcontext
import os
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def main():
    compiler = Path(sys.argv[1])
    (ROOT / ".runs").mkdir(exist_ok=True)
    # Retain native binaries in the ignored run directory, like the desktop runner.
    # Windows virus scanners may briefly lock a just-executed .exe after exit.
    with nullcontext(tempfile.mkdtemp(dir=ROOT / ".runs")) as directory:
        folder = Path(directory)
        environment = dict(os.environ, PYTHONPATH=str(ROOT / "sdk/python"), PYTHONUTF8="1",
                           PYTHONDONTWRITEBYTECODE="1", AM_MAX_EVENTS="20000", TEMP=str(folder), TMP=str(folder))
        environment["PATH"] = str(compiler.parent) + os.pathsep + environment.get("PATH", "")
        for source in sorted((ROOT / "examples").glob("*.py")):
            binary = folder / (source.stem + ".exe")
            subprocess.run([str(compiler), "-std=c++17", "-O0", "-I", str(ROOT / "sdk/cpp"),
                            str(source.with_suffix(".cpp")), "-o", str(binary)], check=True,
                           capture_output=True, env=environment, timeout=30)
            traces, outputs = [], []
            for name, command in [("py", [sys.executable, str(source)]), ("cpp", [str(binary)])]:
                path = folder / (name + ".jsonl")
                environment["AM_TRACE_PATH"] = str(path)
                result = subprocess.run(command, check=True, capture_output=True, env=environment,
                                        cwd=folder, timeout=10)
                outputs.append(result.stdout.decode("utf-8").replace("\r\n", "\n"))
                events = [json.loads(line) for line in path.read_text(encoding="utf-8").splitlines()]
                for event in events:
                    assert event["source"]["line"] > 0, (source, name, event)
                    event.pop("source")
                traces.append(events)
            assert traces[0] == traces[1], "Semantic trace mismatch: " + source.name
            assert outputs[0] == outputs[1], "stdout mismatch: " + source.name
            print(source.stem + ": " + str(len(traces[0])) + " events, Python/C++ identical")
    print("All six paired examples passed.")


if __name__ == "__main__":
    main()

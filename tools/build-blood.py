"""Stage the selected app and Qt adapter, then emit a matched C header and archive."""

import argparse
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]


def stage_package(source, destination):
    destination.mkdir(parents=True, exist_ok=True)
    # This workspace is private to a build configuration. Remove stale sources
    # when a file disappears, including an optional text editor implementation.
    for old in destination.glob("*.blood"):
        if not (source / old.name).is_file():
            old.unlink()
    for path in source.glob("*.blood"):
        shutil.copyfile(path, destination / path.name)


def stage(workspace, source):
    app = workspace / "app"
    stage_package(ROOT / "framework", workspace / "framework")
    stage_package(source, app)
    (workspace / "workspace.blood").write_text(
        'Workspace { members: ["framework", "app"] }\n', encoding="utf-8")

    entry = (ROOT / "host/entry.blood").read_text(encoding="utf-8")
    entry = entry.replace("namespace app", "namespace " + source.name, 1)
    if not (source / "text.blood").exists():
        entry += "\npriv fn update_text(mut s: State, action: Action, text: str) {}\n"
    (app / "entry.blood").write_text(entry, encoding="utf-8")

    exports = (ROOT / "host/exports.def").read_text(encoding="utf-8")
    symbols = re.findall(r"^BQT_API\((\w+)\)$", exports, re.M)
    if not symbols or len(symbols) != len(set(symbols)):
        raise SystemExit("Missing or duplicate symbols in host/exports.def")
    (app / "package.blood").write_text(
        "Package {\n"
        f'    name: "{source.name}", caps: [], deps: [Dep {{ name: "bqt" }}],\n'
        f"    ffi: Ffi {{ symbols: {json.dumps(symbols)} }}\n"
        "}\n", encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", type=Path, required=True)
    parser.add_argument("--app-dir", type=Path, required=True)
    parser.add_argument("--target", required=True)
    parser.add_argument("--mode", choices=("dev", "release"), required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()

    out = args.output.resolve()
    workspace = out / "src"
    stage(workspace, args.app_dir)
    # Blood rejects a database inside a Git checkout. CMake's own outputs can
    # still live in ./build. Each generation gets a private, disposable store.
    compiler = args.compiler.resolve()
    with tempfile.TemporaryDirectory(prefix="blooqt-blood-") as store, \
            tempfile.TemporaryDirectory(dir=workspace) as tmp:
        env = dict(os.environ, BLOOD_DB=str(Path(store) / "db"),
                   XDG_CACHE_HOME=str(Path(store) / "cache"),
                   BLOOD_OFFLINE="1", BLOOD_CPU="generic")
        subprocess.run([compiler, "check"], cwd=workspace, env=env, check=True)
        header = Path(tmp) / "app.h"
        archive = Path(tmp) / "app.a"
        subprocess.run([compiler, "build", args.app_dir.name, "--" + args.mode,
                        "--target", args.target, "--emit", "staticlib",
                        "--emit-header", header, "-o", archive],
                       cwd=workspace, env=env, check=True)
        if not header.stat().st_size or not archive.stat().st_size:
            raise SystemExit("Blood emitted an empty header or archive")
        # Publish only after both outputs succeed. Missing app.a forces a retry
        # even if a build is interrupted between the two atomic replacements.
        (out / "app.a").unlink(missing_ok=True)
        header.replace(out / "app.h")
        archive.replace(out / "app.a")


if __name__ == "__main__":
    main()

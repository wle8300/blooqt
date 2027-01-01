"""Install the pinned, native Blood and Qt kits into a private build prefix."""

import argparse
import hashlib
import os
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile


BLOOD = "https://github.com/anomalyco/blood/releases/download/v0.0.28/blood-0.0.28-"
QT = "https://download.qt.io/online/qtsdkrepository/{}/desktop/qt6_6102/qt6_6102/qt.qt6.6102.{}"
MAC_QT = QT.format("mac_x64", "clang_64") + "/6.10.2-0-202601261210"
LINUX_QT = QT.format("linux_x64", "linux_gcc_64") + "/6.10.2-0-202601261212"
MAC_SUFFIX = "-MacOS-MacOS_15-Clang-MacOS-MacOS_15-X86_64-ARM64.7z"
LINUX_SUFFIX = "-Linux-RHEL_9_4-GCC-Linux-RHEL_9_4-X86_64.7z"

# Archive basename, installation directory, URL, expected SHA-256.
KITS = {
    ("Darwin", "arm64"): [
        ("blood.tar.gz", "toolchain", BLOOD + "macos-arm64.tar.gz",
         "67037f4b13d6e8eacfd9f320dac2a02f9f6fe393263bed06d02ba281db2d9ee1"),
        ("qtbase.7z", "sdk", MAC_QT + "qtbase" + MAC_SUFFIX,
         "29f8ae84c74e5f3b48f136d22971eec321e79645a7087804b8fdf9976a99e01b"),
        ("qtdeclarative.7z", "sdk", MAC_QT + "qtdeclarative" + MAC_SUFFIX,
         "81bfcbe1d1244ff8c7347d5aa309a68fdbe8db71ba696721eebd4935970b9cc7"),
    ],
    ("Linux", "x86_64"): [
        ("blood.tar.gz", "toolchain", BLOOD + "linux-x86_64.tar.gz",
         "6722f48ec0407017595c0539682077132385607710f1657e3766884a6483365b"),
        ("qtbase.7z", "sdk", LINUX_QT + "qtbase" + LINUX_SUFFIX,
         "7963c88a09dedd4dd3820227dfaadb8deec29f62e489f51df643d8686c0655bc"),
        ("qtdeclarative.7z", "sdk", LINUX_QT + "qtdeclarative" + LINUX_SUFFIX,
         "c90470eee0cbb3b833d1c6d379b9ea66843b0c793cef80dbfdc12d547580f861"),
        ("qtwayland.7z", "sdk", LINUX_QT + "qtwayland" + LINUX_SUFFIX,
         "ca0e5e90aff9468f4aded7e961bd2933ec82956f3307c93e3d7635c5c742d94e"),
        ("icu.7z", "sdk/lib", LINUX_QT + "icu-linux-Rhel8.6-x86_64.7z",
         "8913158f4a04d23084a7335f7c75237da6eb3e540533b2e20ef0921418123e94"),
    ],
}


def verify(path, expected):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    if digest.hexdigest() != expected:
        raise SystemExit(f"Checksum mismatch for {path}. Check the archive before retrying.")


def fetch(path, url, expected):
    if path.is_file():
        verify(path, expected)
        return
    with tempfile.TemporaryDirectory(dir=path.parent) as tmp:
        partial = Path(tmp) / path.name
        subprocess.run(["curl", "-fsSL", "--retry", "3", "--proto", "=https",
                        "--proto-redir", "=https", url, "-o", partial], check=True)
        verify(partial, expected)
        partial.replace(path)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--prefix", required=True, type=Path)
    args = parser.parse_args()
    host = platform.system(), platform.machine()
    if host not in KITS:
        raise SystemExit(f"Unsupported native kit: {host}")
    tar = shutil.which("bsdtar" if host[0] == "Linux" else "tar")
    if not tar:
        raise SystemExit("Install libarchive-tools (bsdtar) first.")
    prefix = args.prefix.resolve()
    cache = Path(os.environ.get("BQT_ARCHIVES") or prefix / "archives")
    cache.mkdir(mode=0o700, parents=True, exist_ok=True)
    for name, folder, url, checksum in KITS[host]:
        archive = cache / name
        print(f"Preparing {name}", flush=True)
        fetch(archive, url, checksum)
        dest = prefix / folder
        dest.mkdir(parents=True, exist_ok=True)
        subprocess.run([tar, "-xf", archive, "-C", dest], check=True)

    sdk = prefix / "sdk"
    (sdk / "bin/qt.conf").write_text("[Paths]\nPrefix=..\n", encoding="utf-8")
    subprocess.run([prefix / "toolchain/blood", "--version"], check=True)
    print(f"Ready in {prefix}")


if __name__ == "__main__":
    main()

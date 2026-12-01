#!/usr/bin/env python3
"""Resolve the locked framework and run the existing updater tests without Zig."""
import argparse
import json
from pathlib import Path
import shutil
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--work-dir", type=Path)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    with tempfile.TemporaryDirectory(prefix="ghostty-updater-", dir=args.work_dir) as directory:
        work = Path(directory)
        packages = work / "SourcePackages"
        lock = root / "macos/Ghostty.xcodeproj/project.xcworkspace/xcshareddata/swiftpm/Package.resolved"
        before = lock.read_bytes()
        pin = next(p for p in json.loads(before)["pins"] if p["identity"] == "sparkle")
        version = tuple(map(int, pin["state"]["version"].split(".")))
        if version < (2, 10, 1):
            raise RuntimeError("Sparkle must include the current security fixes")
        subprocess.run([
            "xcodebuild", "-resolvePackageDependencies", "-project", str(root / "macos/Ghostty.xcodeproj"),
            "-scheme", "Ghostty", "-clonedSourcePackagesDirPath", str(packages),
            "-onlyUsePackageVersionsFromResolvedFile", "-disableAutomaticPackageResolution",
        ], check=True)
        if lock.read_bytes() != before:
            raise RuntimeError("Dependency resolution changed the committed lockfile")
        revision = subprocess.check_output([
            "git", "-C", str(packages / "checkouts/Sparkle"), "rev-parse", "HEAD",
        ], text=True).strip()
        if revision != pin["state"]["revision"]:
            raise RuntimeError("The resolved framework differs from the committed revision")
        harness = work / "UpdaterTests"
        source = harness / "Sources/Ghostty"
        tests = harness / "Tests/GhosttyTests"
        source.mkdir(parents=True)
        tests.mkdir(parents=True)
        shutil.copy2(root / "macos/Sources/Features/Update/UpdateViewModel.swift", source)
        for test in (root / "macos/Tests/Update").glob("*.swift"):
            shutil.copy2(test, tests)
        shutil.copytree(packages / "artifacts/sparkle/Sparkle/Sparkle.xcframework",
                        harness / "Sparkle.xcframework", symlinks=True)
        (harness / "Package.swift").write_text('''// swift-tools-version:5.10
import PackageDescription
let package = Package(
    name: "GhosttyUpdaterTests", platforms: [.macOS(.v13)],
    targets: [
        .binaryTarget(name: "Sparkle", path: "Sparkle.xcframework"),
        .target(name: "Ghostty", dependencies: ["Sparkle"]),
        .testTarget(name: "GhosttyTests", dependencies: ["Ghostty", "Sparkle"]),
    ], swiftLanguageVersions: [.v5]
)
''')
        subprocess.run(["swift", "test", "--package-path", str(harness)], check=True)


if __name__ == "__main__":
    main()

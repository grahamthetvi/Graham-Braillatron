#!/usr/bin/env python3
"""Map changed Braillatron sources to the self-test binaries that link them.

Host `make check` runs every registered binary. That is not the same as proof
that a particular change is asserted. This script reads the daemon Makefile's
expanded object lists and the #include graph, then says which focused test to
run — or that no focused test exists.
"""

from __future__ import annotations

import argparse
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
MBE = REPO / "mobile-braille-embosser"
DAEMON = MBE / "daemon-dietpi"
FIRMWARE = MBE / "firmware-arduino"
SHARED = MBE / "shared"
SOURCE_SUFFIXES = {".c", ".cpp", ".h", ".hpp", ".ino"}
SMOKE_BINS = {"braillatron-ui-test"}
RUNTIME_BINS = {
    "braillatron-ui",
    "braillatron-connectd",
    "braillatron-displayd",
    "braillatron-sentinel",
}
LIBLOUIS_BIN = "braillatron-liblouis-test"
INCLUDE_PREFIXES = ("#include",)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "paths",
        nargs="*",
        help="repo-relative paths; default is the working tree vs HEAD",
    )
    parser.add_argument(
        "--check-registry",
        action="store_true",
        help="fail if a self-test is not wired into make check",
    )
    args = parser.parse_args()

    graph = BuildGraph.load()
    status = 0
    if args.check_registry:
        status = graph.check_registry()
        if status != 0:
            return status
        status = graph.self_test()
        if status != 0:
            return status

    if args.check_registry and not args.paths:
        return 0

    paths = args.paths or changed_files()
    if not paths:
        print("changed: none (working tree matches HEAD)")
        print("pass paths, or edit files and run this again")
        return 0

    print(graph.report([normalize(path) for path in paths]))
    return 0


def changed_files() -> list[str]:
    files: set[str] = set()
    listed = subprocess.run(
        ["git", "diff", "--name-only", "HEAD"],
        cwd=REPO,
        text=True,
        capture_output=True,
        check=False,
    )
    if listed.returncode != 0:
        return []
    files.update(line for line in listed.stdout.splitlines() if line)
    untracked = subprocess.run(
        ["git", "ls-files", "--others", "--exclude-standard"],
        cwd=REPO,
        text=True,
        capture_output=True,
        check=True,
    )
    files.update(line for line in untracked.stdout.splitlines() if line)
    return sorted(files)


def normalize(path: str) -> str:
    candidate = Path(path)
    if candidate.is_absolute():
        try:
            return candidate.resolve().relative_to(REPO).as_posix()
        except ValueError:
            return path
    return path


class BuildGraph:
    def __init__(
        self,
        bin_objs: dict[str, list[str]],
        check_bins: list[str],
        all_bins: list[str],
        includers: dict[Path, list[Path]],
    ) -> None:
        self.bin_objs = bin_objs
        self.check_bins = check_bins
        self.all_bins = all_bins
        self.includers = includers
        self.obj_bins: dict[str, set[str]] = defaultdict(set)
        for binary, objects in bin_objs.items():
            for obj in objects:
                self.obj_bins[obj].add(binary)

    @classmethod
    def load(cls) -> BuildGraph:
        bin_vars, unmatched = parse_binary_rules()
        if unmatched:
            joined = "\n".join(unmatched)
            raise SystemExit(f"unparsed binary rules in targets.mk:\n{joined}")
        names = ["CHECK_TEST_BINS", "ALL_BINS", *sorted(set(bin_vars.values()))]
        expanded = expand_make_vars(names)
        bin_objs = {
            binary: expanded[var].split()
            for binary, var in bin_vars.items()
        }
        return cls(
            bin_objs,
            expanded["CHECK_TEST_BINS"].split(),
            expanded["ALL_BINS"].split(),
            include_index(),
        )

    def check_registry(self) -> int:
        problems: list[str] = []
        check = set(self.check_bins)
        known = set(self.bin_objs)
        for binary in self.check_bins:
            if binary not in known:
                problems.append(f"{binary} is in CHECK_TEST_BINS but has no link rule")
                continue
            if not any("self_test" in obj for obj in self.bin_objs[binary]):
                problems.append(f"{binary} is in CHECK_TEST_BINS but links no self-test")

        for binary in self.all_bins:
            if binary.endswith("-test") and binary not in check and binary != LIBLOUIS_BIN:
                problems.append(f"{binary} is built but not run by make check or check-liblouis")

        for cpp in sorted(DAEMON.rglob("*_self_test.cpp")):
            obj = daemon_obj(cpp)
            bins = self.obj_bins.get(obj, set())
            if bins & check:
                continue
            if LIBLOUIS_BIN in bins:
                continue
            rel = cpp.relative_to(REPO).as_posix()
            problems.append(f"{rel} is not linked into make check or check-liblouis")

        sketch = FIRMWARE / "firmware-arduino.ino"
        sketch_text = sketch.read_text(encoding="utf-8") if sketch.is_file() else ""
        if "braillatron_setup();" not in sketch_text or "braillatron_loop();" not in sketch_text:
            problems.append(
                "firmware-arduino.ino must call braillatron_setup() and braillatron_loop(); "
                "that sketch is the Micro firmware CI compiles"
            )

        if problems:
            print("test registry failed:", file=sys.stderr)
            for problem in problems:
                print(f"  {problem}", file=sys.stderr)
            return 1

        self_test_count = len(list(DAEMON.rglob("*_self_test.cpp")))
        print(
            f"test registry ok: {self_test_count} self-tests, "
            f"{len(self.check_bins)} binaries in make check, "
            "liblouis only in make check-liblouis"
        )
        return 0

    def self_test(self) -> int:
        problems: list[str] = []
        dictionary = self.analyze_paths(
            ["mobile-braille-embosser/daemon-dietpi/src/documents/dictionary_store.cpp"]
        )
        if "braillatron-dictionary-test" not in dictionary.focused:
            problems.append("dictionary_store.cpp did not map to braillatron-dictionary-test")
        if dictionary.focused.keys() <= SMOKE_BINS:
            problems.append("dictionary_store.cpp mapped only to the UI smoke test")

        radio = self.analyze_paths(
            ["mobile-braille-embosser/daemon-dietpi/src/ui/apps/radio_app.cpp"]
        )
        if radio.proof != "none":
            problems.append(
                "radio_app.cpp unexpectedly has a focused self-test; update which-tests.py "
                "self_test() if that coverage is real"
            )

        protocol = self.analyze_paths(["mobile-braille-embosser/shared/protocol.h"])
        if not protocol.firmware:
            problems.append("shared/protocol.h did not require a firmware compile")
        if "make check" not in protocol.commands:
            problems.append("shared/protocol.h did not require make check")
        if "braillatron-calculator-test" in protocol.focused:
            problems.append("protocol.h was treated as asserted by the calculator test")

        dictionary_header = self.analyze_paths(
            ["mobile-braille-embosser/daemon-dietpi/src/documents/dictionary_store.h"]
        )
        if "braillatron-dictionary-test" not in dictionary_header.focused:
            problems.append("dictionary_store.h did not map to braillatron-dictionary-test")

        if problems:
            print("which-tests self-test failed:", file=sys.stderr)
            for problem in problems:
                print(f"  {problem}", file=sys.stderr)
            return 1
        print("which-tests self-test ok")
        return 0

    def report(self, paths: list[str]) -> str:
        return self.analyze_paths(paths).render()

    def analyze_paths(self, paths: list[str]) -> Analysis:
        analysis = Analysis()
        for path in paths:
            analysis.changed.append(path)
            full = REPO / path
            if not full.exists():
                analysis.notes.append(f"{path} does not exist")
                continue
            if is_build_metadata(path):
                analysis.force_make_check = True
                analysis.notes.append(f"{path} changes the build graph; run make check")
                continue
            if is_docs(path):
                analysis.notes.append(f"{path} has no runtime self-test")
                continue
            if is_deploy(path):
                analysis.runtime_change = True
                analysis.notes.append(
                    f"{path} is installed onto the Pi; no host self-test covers it"
                )
                continue

            sources = self.affected_sources(full.resolve())
            if not sources and path_is_source(full):
                sources = {full.resolve()}
            if not sources:
                analysis.notes.append(f"{path} matched no compiled source")
                continue

            path_focused = False
            for binary in sorted(self.focused_bins_for(full.resolve())):
                path_focused = True
                analysis.focused.setdefault(binary, self.assertion_files(binary))
                if binary == LIBLOUIS_BIN:
                    analysis.liblouis = True
            for source in sources:
                rel = repo_rel(source)
                if "/experiments/" in rel:
                    analysis.notes.append(f"{rel} is outside the Micro firmware build")
                    continue
                if rel.startswith("mobile-braille-embosser/firmware-arduino/"):
                    analysis.firmware = True
                    continue
                if rel.startswith("mobile-braille-embosser/shared/protocol."):
                    analysis.firmware = True
                    analysis.force_make_check = True
                obj = source_obj(source)
                if obj is None:
                    if source.suffix in {".c", ".cpp", ".ino"}:
                        analysis.firmware = True
                    continue
                objects = alias_objects(obj)
                bins: set[str] = set()
                for item in objects:
                    bins |= self.obj_bins.get(item, set())
                if LIBLOUIS_BIN in bins or "liblouis" in rel:
                    analysis.liblouis = True
                analysis.smoke |= bins & SMOKE_BINS
                analysis.runtime |= bins & RUNTIME_BINS
            if path.startswith("mobile-braille-embosser/shared/"):
                analysis.force_make_check = True
                analysis.firmware = analysis.firmware or path.startswith(
                    "mobile-braille-embosser/shared/protocol."
                )
            if is_daemon_code(path) and not path_focused:
                analysis.uncovered.append(path)
            if is_daemon_code(path) or path.startswith("mobile-braille-embosser/shared/"):
                analysis.runtime_change = bool(analysis.runtime) or analysis.runtime_change
            if (
                path.startswith("mobile-braille-embosser/firmware-arduino/")
                and "/experiments/" not in path
            ):
                analysis.firmware = True
                analysis.runtime_change = True
        if len(analysis.focused) >= 6:
            analysis.force_make_check = True
        analysis.commands = analysis.command_list()
        return analysis

    def focused_bins_for(self, path: Path) -> set[str]:
        """Bins whose self-test compiles this file directly.

        A header included only through some other module is not treated as
        asserted by that module's test.
        """
        bins: set[str] = set()
        if path.suffix in {".c", ".cpp"}:
            obj = source_obj(path)
            if obj is not None:
                for item in alias_objects(obj):
                    bins |= self.obj_bins.get(item, set())
        elif path.suffix in {".h", ".hpp"}:
            for includer in self.includers.get(path, []):
                if includer.suffix not in {".c", ".cpp"} or "self_test" not in includer.name:
                    continue
                obj = source_obj(includer)
                if obj is not None:
                    bins |= self.obj_bins.get(obj, set())
        return {
            binary
            for binary in bins
            if binary not in SMOKE_BINS and binary not in RUNTIME_BINS
        }

    def affected_sources(self, start: Path) -> set[Path]:
        resolved = start.resolve()
        if resolved.suffix in {".c", ".cpp", ".ino"}:
            return {resolved}
        if resolved.suffix not in {".h", ".hpp"}:
            return set()
        seen = {resolved}
        stack = [resolved]
        sources: set[Path] = set()
        while stack:
            header = stack.pop()
            for includer in self.includers.get(header, []):
                if includer in seen:
                    continue
                seen.add(includer)
                if includer.suffix in {".c", ".cpp", ".ino"}:
                    sources.add(includer)
                else:
                    stack.append(includer)
        return sources

    def assertion_files(self, binary: str) -> list[str]:
        files: list[str] = []
        for obj in self.bin_objs.get(binary, []):
            if "self_test" not in obj:
                continue
            source = obj_source(obj)
            if source is not None:
                files.append(repo_rel(source))
        return files


class Analysis:
    def __init__(self) -> None:
        self.changed: list[str] = []
        self.focused: dict[str, list[str]] = {}
        self.smoke: set[str] = set()
        self.runtime: set[str] = set()
        self.uncovered: list[str] = []
        self.notes: list[str] = []
        self.firmware = False
        self.liblouis = False
        self.force_make_check = False
        self.runtime_change = False
        self.commands: list[str] = []

    @property
    def proof(self) -> str:
        if self.uncovered and self.focused:
            return "partial — some files have no focused self-test"
        if self.focused and self.firmware:
            return "host self-test plus firmware compile"
        if self.focused:
            return "host self-test"
        if self.firmware and not self.uncovered:
            return "firmware compile only"
        return "none"

    def command_list(self) -> list[str]:
        commands: list[str] = []
        if self.force_make_check or (self.focused and len(self.focused) >= 6):
            commands.append("make check")
        else:
            for binary in self.focused:
                if binary == LIBLOUIS_BIN:
                    continue
                commands.append(
                    f"make -C mobile-braille-embosser/daemon-dietpi {binary}"
                )
                commands.append(f"mobile-braille-embosser/daemon-dietpi/{binary}")
        if self.liblouis or LIBLOUIS_BIN in self.focused:
            commands.append("make check-liblouis")
        if self.firmware:
            commands.append("make -C mobile-braille-embosser/firmware-arduino compile")
        return commands

    def render(self) -> str:
        lines = [f"proof: {self.proof}"]
        lines.append("changed:")
        for path in self.changed:
            lines.append(f"  {path}")
        if self.focused:
            lines.append("focused:")
            for binary, assertions in self.focused.items():
                lines.append(f"  {binary}")
                for assertion in assertions:
                    lines.append(f"    assertion: {assertion}")
        if self.uncovered:
            lines.append("uncovered:")
            for path in self.uncovered:
                lines.append(f"  {path}")
            if self.smoke:
                lines.append(
                    "  braillatron-ui-test links the UI and only checks missing-hardware startup"
                )
        if self.runtime:
            lines.append("runtime:")
            for binary in sorted(self.runtime):
                lines.append(f"  {binary}")
        env = MBE / ".cursor" / "pi.local.env"
        if self.runtime_change or self.firmware or self.runtime:
            lines.append(f"pi env: {'present' if env.is_file() else 'missing'}")
        lines.append(f"firmware: {'yes' if self.firmware else 'no'}")
        lines.append("host command:")
        if self.commands:
            for command in self.commands:
                lines.append(f"  {command}")
        else:
            lines.append("  none")
        lines.append("gap:")
        if self.proof == "none" or self.proof.startswith("partial"):
            lines.append(
                "  No focused self-test asserts the uncovered files. make check can still pass."
            )
            lines.append(
                "  Add an assertion that fails if the new behavior is wrong, then rerun that binary."
            )
        if self.focused:
            names = ", ".join(
                Path(assertion).name
                for assertions in self.focused.values()
                for assertion in assertions
            )
            if names:
                lines.append(
                    f"  A passing binary proves only what {names} asserts. "
                    "If the new behavior is not in those files, add it and rerun."
                )
        if self.firmware:
            lines.append("  Firmware compile proves the Micro sketch builds. It does not prove ISR or pin behavior.")
        if self.runtime_change or self.runtime:
            lines.append(
                "  On-device UI, speech, network, and motors are not proved here. "
                "Build on the Pi when pi env is present."
            )
        for note in self.notes:
            lines.append(f"  {note}")
        return "\n".join(lines)


def parse_binary_rules() -> tuple[dict[str, str], list[str]]:
    mapping: dict[str, str] = {}
    unmatched: list[str] = []
    for raw in (DAEMON / "make" / "targets.mk").read_text(encoding="utf-8").splitlines():
        line = raw.strip()
        if not line.startswith("braillatron-") or ":" not in line:
            continue
        binary, rest = line.split(":", 1)
        rest = rest.strip()
        if rest.startswith("$(") and rest.endswith(")") and rest.count("$") == 1:
            mapping[binary] = rest[2:-1]
        else:
            unmatched.append(line)
    return mapping, unmatched


def expand_make_vars(names: list[str]) -> dict[str, str]:
    recipe = ["dump-which-tests:"]
    for name in names:
        recipe.append(f"\t@printf 'VAR\\t%s\\t%s\\n' '{name}' '$({name})'")
    completed = subprocess.run(
        [
            "make",
            "-C",
            str(DAEMON),
            "-s",
            "--no-print-directory",
            "--eval",
            "\n".join(recipe) + "\n",
            "dump-which-tests",
        ],
        text=True,
        capture_output=True,
        check=False,
    )
    if completed.returncode != 0:
        raise SystemExit(completed.stderr.strip() or "make failed while expanding test objects")
    values: dict[str, str] = {}
    for line in completed.stdout.splitlines():
        if not line.startswith("VAR\t"):
            continue
        _, name, value = line.split("\t", 2)
        values[name] = value
    missing = [name for name in names if name not in values]
    if missing:
        raise SystemExit("make did not expand: " + ", ".join(missing))
    return values


def include_index() -> dict[Path, list[Path]]:
    includers: dict[Path, list[Path]] = defaultdict(list)
    for source in iter_sources():
        resolved = source.resolve()
        for spec in quoted_includes(source):
            header = resolve_include(source, spec)
            if header is not None:
                includers[header].append(resolved)
    return includers


def iter_sources() -> list[Path]:
    found: list[Path] = []
    for root in (DAEMON / "src", SHARED, FIRMWARE / "src"):
        for path in root.rglob("*"):
            if path.is_file() and path.suffix in SOURCE_SUFFIXES and "experiments" not in path.parts:
                found.append(path)
    sketch = FIRMWARE / "firmware-arduino.ino"
    if sketch.is_file():
        found.append(sketch)
    return found


def quoted_includes(path: Path) -> list[str]:
    specs: list[str] = []
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        stripped = line.strip()
        if not stripped.startswith(INCLUDE_PREFIXES):
            continue
        if '"' not in stripped:
            continue
        specs.append(stripped.split('"', 2)[1])
    return specs


def resolve_include(includer: Path, spec: str) -> Path | None:
    candidates = [includer.parent / spec]
    parts = includer.parts
    if "daemon-dietpi" in parts:
        candidates.extend((DAEMON / "src" / spec, SHARED / spec))
    if "firmware-arduino" in parts:
        candidates.extend((FIRMWARE / "src" / spec, SHARED / spec))
    if "shared" in parts:
        candidates.extend((SHARED / spec, DAEMON / "src" / spec))
    for candidate in candidates:
        if candidate.is_file():
            return candidate.resolve()
    return None


def daemon_obj(cpp: Path) -> str:
    return cpp.relative_to(DAEMON).with_suffix(".o").as_posix()


def source_obj(source: Path) -> str | None:
    resolved = source.resolve()
    try:
        relative = resolved.relative_to(DAEMON)
    except ValueError:
        relative = None
    if relative is not None and relative.suffix in {".c", ".cpp"}:
        return relative.with_suffix(".o").as_posix()
    try:
        shared = resolved.relative_to(SHARED)
    except ValueError:
        return None
    if shared.suffix in {".c", ".cpp"}:
        return f"../shared/{shared.with_suffix('.o').as_posix()}"
    return None


def alias_objects(obj: str) -> list[str]:
    if obj == "src/documents/liblouis_bridge.o":
        return [obj, "src/documents/liblouis_bridge_louis.o"]
    return [obj]


def obj_source(obj: str) -> Path | None:
    if obj.startswith("../shared/"):
        stem = Path(obj).with_suffix("")
        for suffix in (".c", ".cpp"):
            candidate = (DAEMON / stem).with_suffix(suffix)
            if candidate.is_file():
                return candidate
        return None
    base = DAEMON / obj
    for suffix in (".cpp", ".c"):
        candidate = base.with_suffix(suffix)
        if candidate.is_file():
            return candidate
    return None


def repo_rel(path: Path) -> str:
    return path.resolve().relative_to(REPO).as_posix()


def path_is_source(path: Path) -> bool:
    return path.suffix in SOURCE_SUFFIXES


def is_docs(path: str) -> bool:
    return path.endswith((".md", ".mdc")) or "/specs/" in path


def is_deploy(path: str) -> bool:
    markers = (
        "/deploy/",
        "/config/",
        ".service",
        ".timer",
        ".conf",
    )
    return any(marker in path or path.endswith(marker.lstrip("/")) for marker in markers)


def is_build_metadata(path: str) -> bool:
    return path.endswith(("Makefile", ".mk")) or path.endswith("which-tests.py")


def is_daemon_code(path: str) -> bool:
    return path.startswith("mobile-braille-embosser/daemon-dietpi/src/")


if __name__ == "__main__":
    sys.exit(main())

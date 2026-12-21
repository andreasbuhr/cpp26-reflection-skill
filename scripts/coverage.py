#!/usr/bin/env python3
"""Which <meta> functions are exercised by the tasks (reference solutions + hidden checks)?

  scripts/coverage.py [path/to/meta-header]     default: docker cat of the image's header

Prints every name declared in namespace std::meta (plus the std::define_static_* family) with the
tasks that use it, and the list of names no task uses. Writes tasks/COVERAGE.md.
"""
import pathlib, re, subprocess, sys

REPO = pathlib.Path(__file__).resolve().parent.parent
if len(sys.argv) > 1:
    hdr = pathlib.Path(sys.argv[1]).read_text()
else:
    hdr = subprocess.run(["docker", "run", "--rm", "cpp26-reflection-gcc:latest", "sh", "-c",
                          "cat /opt/gcc-trunk/include/c++/*/meta"], capture_output=True, text=True).stdout
names = set(re.findall(r"\b((?:is|has|can|u8)?[a-z_0-9]+)\s*\(", hdr))
names |= {"access_context", "exception", "member_offset", "data_member_options", "operators", "info"}
names = {n for n in names if not n.startswith("_") and len(n) > 3 and n not in
         {"noexcept", "requires", "decltype", "sizeof", "static_assert", "operator", "defined", "size", "data",
          "string_view", "u8string_view", "vector", "span", "pair", "return", "initializer_list", "from_range",
          "what", "u8what", "from", "where", "bytes", "bits", "total_bits", "throw", "move", "ranges", "begin",
          "end", "source_location", "current", "unprivileged", "unchecked", "scope", "designating_class", "via",
          "__has_include", "explicit", "to_address", "empty", "optional", "constexpr", "consteval"}}
names |= {"what", "from", "where", "u8what", "current", "unprivileged", "unchecked", "scope", "designating_class",
          "via", "total_bits"}
used = {}
for task in sorted((REPO / "tasks").glob("[0-9]*")):
    text = "\n".join(f.read_text(errors="replace") for d in ("reference", "check")
                     for f in (task / d).rglob("*") if f.is_file())
    for n in names:
        if re.search(r"(?<![A-Za-z_0-9])" + re.escape(n) + r"(?![A-Za-z_0-9])", text):
            used.setdefault(n, []).append(task.name[:2])
out = ["# `<meta>` coverage by the tasks", "",
       f"{len(used)} of {len(names)} names are used by at least one reference solution or hidden check.", "",
       "## Not exercised", "", ", ".join(f"`{n}`" for n in sorted(names - used.keys())) or "none", "",
       "## Exercised", "", "| name | tasks |", "|---|---|"]
out += [f"| `{n}` | {' '.join(t)} |" for n, t in sorted(used.items())]
(REPO / "tasks/COVERAGE.md").write_text("\n".join(out) + "\n")
print("\n".join(out[:7]))

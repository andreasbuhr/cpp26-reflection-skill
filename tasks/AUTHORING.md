# How a task is laid out

```
tasks/NN-slug/
  task.md        the prompt given to the agent (tasks/ENVIRONMENT.md is appended automatically)
  files/         optional starter files copied into the agent's work dir (it may read them)
  check/         hidden; copied to <work>/_check only after the agent has finished
    check.sh     run inside the container with cwd=<work>; exit 0 = pass
    test.cpp ... whatever check.sh needs
  reference/     a solution that passes the check (never shown to the agent)
```

Rules for a good task

1. **One deliverable with a precise contract.** Usually a header `solution.hpp` with everything in
   `namespace sol`. `task.md` states exact names, signatures, output formats and edge-case behaviour,
   because the agent cannot see the hidden test. Give one or two examples.
2. **Say what to compute, not how.** Do not name the `<meta>` functions or the splice syntax that the
   solution needs; the point is to find out whether the model knows them. Do require "use C++26
   reflection; no macros, no per-type hand-written code" and make the hidden test use types the
   agent has never seen, so that generic code is the only way to pass.
3. **Dense.** A task should need many different functions of its topic and include the awkward cases
   (private members, bit-fields, unnamed things, references, templates, aliases, overloads ...).
   A run should still be finishable in roughly 5-15 minutes.
4. **Deterministic hidden check.** Prefer `static_assert` for compile-time facts and a small runtime
   `main` printing `PASS`. `check.sh` uses `set -e`, compiles with
   `g++ -std=c++26 -freflection -I. ...` and first checks that `solution.hpp` compiles on its own.
   Do not depend on implementation-defined text such as `display_string_of` output.
5. **Verified.** `scripts/check_reference.sh tasks/NN-slug` must print `ok`, and a deliberately wrong
   solution must fail.
6. Nothing in `task.md` or `files/` may reveal the reference solution.

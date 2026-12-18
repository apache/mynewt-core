<!--
#
# Licensed to the Apache Software Foundation (ASF) under one
# or more contributor license agreements.  See the NOTICE file
# distributed with this work for additional information
# regarding copyright ownership.  The ASF licenses this file
# to you under the Apache License, Version 2.0 (the
# "License"); you may not use this file except in compliance
# with the License.  You may obtain a copy of the License at
#
# http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing,
# software distributed under the License is distributed on an
# "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY
# KIND, either express or implied.  See the License for the
# specific language governing permissions and limitations
# under the License.
#
-->

# Apache Mynewt Core Tools

- **`mynewt-format.py`**: coding style checker and fixer. Configured by
  [`.mynewt-format`](../.mynewt-format); files to skip are listed in
  [`.mynewt-format-ignore`](../.mynewt-format-ignore).
- **`mynewt_style/`**: the engine, its rules (`mynewt_style/rules/`, see the
  [rules README](mynewt_style/rules/README.md)) and unit tests.
- **[`mynewt_style/CODING_STANDARDS.md`](mynewt_style/CODING_STANDARDS.md)**: the
  coding standard the tool checks, rule by rule.

- **`mynewt-format-setup.sh`**: installs the tool as a `mynewt-format`
  command, for use in other Mynewt repositories (see below).

- **`release/`**: scripts for creating and signing the artifacts of an Apache
  Mynewt release, see the [release tools README](release/README.md).

mynewt-format lives only here. Other Mynewt repositories, such as
apache-mynewt-nimble, do not carry a copy: both developers and CI use the
tool from mynewt-core. All Mynewt repositories are checked with the options
in `.mynewt-format` here (`--config`); each keeps only its own
`.mynewt-format-ignore` (`--ignore-file`).

## mynewt-format.py

Requires Python 3.11+ and nothing else. Unlike a whole-file formatter it only
touches code that breaks a rule, so hand-made line breaks and aligned blocks
stay as they are.

```bash
python3 tools/mynewt-format.py                 # check what you changed (working tree)
python3 tools/mynewt-format.py -d               # show proposed fixes as a diff
python3 tools/mynewt-format.py -i               # review each fix: y/n/a/s/A/q
python3 tools/mynewt-format.py -f               # apply all fixes
python3 tools/mynewt-format.py --staged         # check what is staged for commit
python3 tools/mynewt-format.py --git-diff origin/master
                                                # check what changed on this branch (CI)
python3 tools/mynewt-format.py path/to/file.c   # changed lines of given files/dirs
python3 tools/mynewt-format.py --whole-files path/to/file.c
                                                # every line of given files/dirs
python3 tools/mynewt-format.py --all            # every line of the whole repository
python3 tools/mynewt-format.py --report list    # one line per problem (for editors, scripts)
python3 tools/mynewt-format.py --list-rules     # every rule, -v for full details
python3 tools/mynewt-format.py --explain define-alignment
python3 tools/mynewt-format.py --install-hook   # pre-commit check of staged lines
```

By default only lines changed according to git are reported and fixed (new
files completely), so older code that predates a rule does not get in the
way; `--whole-files` or `--all` check everything. Each problem is shown with
its source line and, when it can be fixed, the proposed fix right below it;
`--report list` prints one `file:line:col` line per problem instead. CI runs it the same way on
every pull request as the coding style check: it prints problems and proposed
fixes, and leaves a review comment naming the rule on each changed line that
breaks it, or a single comment recommending a local run when there are more
than 50 problems (`.github/actions/mynewt-format-check` and
`mynewt-format-comments`). Errors fail the check, warnings are only reported
and commented on. The `skip-style-check` pull request label makes errors not
fail the check either; use it only when a rule cannot be satisfied or silenced,
and explain why in the pull request. To silence a rule locally, use a comment:

```c
x = foo;       /* mynewt-format: ignore line-length */
/* mynewt-format: ignore-next-line */
/* mynewt-format: off */  ...  /* mynewt-format: on */
```

Existing `/* clang-format off */` ... `/* clang-format on */` regions are
honoured too.

The exit status is 0 when clean, 1 when problems were found (or `-d` proposes
changes), and 2 on usage or configuration errors. `--format github` prints
GitHub Actions annotations; `--format json` prints one JSON object per problem
(path, line, column, rule, severity, message, fixable, source).

### Using it in other repositories (NimBLE)

One copy of the tool and its options serves every repository. `--config`
selects the options of mynewt-core and `--ignore-file` the ignore file of the
repository being checked (without it, the one next to the config is used). In
a newt project mynewt-core is already checked out next to NimBLE:

```bash
cd repos/apache-mynewt-nimble
python3 ../apache-mynewt-core/tools/mynewt-format.py \
    --config ../apache-mynewt-core/.mynewt-format --ignore-file .mynewt-format-ignore
```

To get a `mynewt-format` command (a link in `~/.local/bin` to this checkout,
so it follows `git pull`) and, optionally, a pre-commit hook in NimBLE:

```bash
/path/to/mynewt-core/tools/mynewt-format-setup.sh --hook /path/to/mynewt-nimble
mynewt-format --config /path/to/mynewt-core/.mynewt-format \
    --ignore-file .mynewt-format-ignore -i
```

The hook passes both options itself. Or just add an alias to `~/.bashrc`:

```bash
alias mynewt-format='python3 /path/to/mynewt-core/tools/mynewt-format.py --config /path/to/mynewt-core/.mynewt-format --ignore-file .mynewt-format-ignore'
```

In CI, other repositories use the actions of mynewt-core, which run the tool
with its options from the same mynewt-core ref as the action (e.g. `@master`)
and the repository's own `.mynewt-format-ignore`:
`apache/mynewt-core/.github/actions/mynewt-format-check` in the
`pull_request` workflow, after checking out the pull request head
(`github.event.pull_request.head.sha`) with full history,
and `apache/mynewt-core/.github/actions/mynewt-format-comments` in a workflow
of their own triggered by `workflow_run` of that workflow (see
`.github/workflows/mynewt_format_comments.yml`).

Tests: `python3 -m unittest discover -s tools/mynewt_style/tests`

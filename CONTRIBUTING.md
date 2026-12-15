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

# Contributing to Apache Mynewt

Anybody who works with Apache Mynewt can be a contributing member of the
community that develops and deploys it. This document describes how changes
are made, what pull requests and commits should look like, and which of these
rules are checked by CI.

## Contents

1. [Before you start](#before-you-start)
2. [Pull requests](#pull-requests)
3. [Commit messages](#commit-messages)
4. [Coding style](#coding-style)
5. [Licensing](#licensing)
6. [Documentation and tests](#documentation-and-tests)
7. [Bugs and feature requests](#bugs-and-feature-requests)
8. [Communication](#communication)

## Before you start

* Discuss large changes before starting work on them: open a GitHub issue or
  write to the developer mailing list
  [dev@mynewt.apache.org](mailto:dev@mynewt.apache.org).
* Avoid breaking public APIs; discuss such changes first.
* [Slack](https://mynewt.apache.org/community/) can be used for quicker
  discussion; summarize its conclusions in the issue, pull request or on the
  mailing list.

## Pull requests

* Fork the repository and work on a personal feature branch; never commit
  directly to `master`.
* Keep a pull request focused: one topic or issue per pull request. Split
  large changes into smaller pull requests where possible, they are easier to
  review.
* Keep functional changes and formatting or cleanups in separate commits.
  Cleanups not needed by the change are best sent as a separate pull request.
* Rebase on `master` instead of merging it: `master` has linear history and
  CI rejects merge commits. Maintainers merge pull requests by rebasing (or
  squashing) them.
* Each commit should build (even if the feature is not complete yet), so that
  `git bisect` works.
* Fixes of earlier commits of the same pull request are squashed into those
  commits (`git rebase -i master`), not added as new commits. `fixup!`,
  `squash!` and WIP commits are rejected by CI.
* Give the pull request a clear title and describe what is changed and why,
  and how it was tested.
* Note in the description when third-party code or a new external dependency
  is added.
* Add optional features behind syscfg settings (`syscfg.yml`,
  `MYNEWT_VAL(...)`).
* Open the pull request as a draft when it is not ready to be merged, and
  mention people whose early feedback you want.
* Respond to review comments by updating the commits and force pushing the
  branch.
* Fix the problems reported by CI; build failures block merging.
* CI of first-time contributors runs after a maintainer approves it
  (`needs-ci-approval` label). The `workflows-outdated` label means CI of
  `master` changed since the branch was made; rebase to run the current one.

CI checks every pull request:

| Check                 | What it checks                                  | Run locally                                               |
|-----------------------|-------------------------------------------------|-----------------------------------------------------------|
| Coding style          | [Coding style](#coding-style) of changed lines  | `python3 tools/mynewt-format.py --git-diff origin/master` |
| Check commit messages | [Commit messages](#commit-messages)             | `.github/scripts/check_commits.py origin/master`          |
| Licensing             | [License headers](#licensing) (Apache RAT)      | `.github/check_license.py` (needs `apache-rat.jar`)       |
| Doxygen Check         | Doxygen comments of changed `kernel/os` headers | `.github/check_doxygen.py`                                |
| Build                 | Apps, bootloader and test targets build         | `newt build TARGET`                                       |
| Run unit tests        | Unit tests pass                                 | `newt test all`                                           |

## Commit messages

```
subsystem: Short description of the change

Body explaining what was wrong or missing and why the change is made,
lines of at most 72 characters.

Signed-off-by: Name <email>
```

* **Subject** is `subsystem: Description`, at most 72 characters, with one
  space after the colon. The description starts with a capital letter, is in
  imperative mood ("Fix", not "Fixed" or "Fixes") and does not end with a
  period.
* **Subsystem** names the part of the code that is changed. It is a path:
  its first two `/` separated parts must be directory or file names of files
  changed by the commit, deeper parts are not checked, e.g. `hw/mcu/stm32f4`
  for `hw/mcu/stm/stm32f4xx/src/clock_stm32f4xx.c`. Names that are not paths
  (e.g. `ci` for `.github`, `docs`, `all`) are listed in
  [`.github/commit-subsystems`](.github/commit-subsystems).
* **Body** is required and separated from the subject by an empty line. It
  explains what and why rather than how: the diff shows how. Lines are at most
  72 characters.
* **Tags** are optional. If present, they are the last paragraph, separated
  from the body by an empty line: `Signed-off-by`, `Co-authored-by`,
  `Reviewed-by`, `Acked-by`, `Tested-by`, `Reported-by`, `Suggested-by`
  (`Name <email>`), and `Assisted-by`, `Generated-by` (e.g.
  `Assisted-by: Tool (model)`). The 72 characters limit does not apply to them.
* When the commit fixes a reported issue, reference it in the body, e.g.
  `Fixes #123`.
* Subjects made by `git revert` are accepted as they are.

Good:

```
kernel/os: Fix missed task wakeup on concurrent interrupt

Under high interrupt load tasks were occasionally not woken up, because
the ready list was not locked while being updated.

Fixes #123
```

Bad:

```
fix bug in os_sched.c

change while loop to for loop and add a lock
```

Check commits of your branch before pushing:

```sh
.github/scripts/check_commits.py origin/master
```

## Coding style

The coding style is summarized in [CODING_STANDARDS.md](CODING_STANDARDS.md);
the complete standard, rule by rule, is
[tools/mynewt_style/CODING_STANDARDS.md](tools/mynewt_style/CODING_STANDARDS.md).
It is checked on pull requests by mynewt-format (`tools/mynewt-format.py`),
which reports problems on changed lines only: errors fail the check, warnings
are only reported.

```sh
python3 tools/mynewt-format.py -i --git-diff origin/master   # review fixes one by one
python3 tools/mynewt-format.py --explain RULE                # what a rule wants and why
python3 tools/mynewt-format.py --install-hook                # check staged lines on commit
```

See [tools/README.md](tools/README.md) for all options and for using it in
other Mynewt repositories (e.g. apache-mynewt-nimble).

If a rule gives a wrong result, silence it for the affected lines
(`/* mynewt-format: ignore RULE */`). Only when that is not possible, the
`skip-style-check` label makes errors not fail the check; explain why in the
pull request.

## Licensing

* New files have the Apache License header at the top, see
  [CODING_STANDARDS.md](CODING_STANDARDS.md#headers).
* Files copied from other projects keep their original, Apache compatible,
  license header. Files that cannot have a header are listed in
  [`.rat-excludes`](.rat-excludes).
* See [Applying the Apache License](https://www.apache.org/legal/apply-license.html).

## Documentation and tests

* Public APIs are documented with Doxygen comments in their headers.
* Documentation is in [docs](docs); update it together with the code it
  describes.
* Add tests for new features and bug fixes where possible, and run
  `newt test all` before submitting.

## Bugs and feature requests

* Report bugs and request features on
  [GitHub Issues](https://github.com/apache/mynewt-core/issues). For bugs,
  include a self-contained reproduction case where possible.
* Report security vulnerabilities privately, as described in
  [SECURITY.md](SECURITY.md).

## Communication

Be excellent to each other.

* Treat everyone with respect, newcomers and long-time maintainers alike, and
  assume good intent.
* Be patient with questions and mistakes, and point to helpful resources.
* Keep feedback constructive and about the code or the problem; avoid
  sarcasm, dismissiveness and personal attacks.
* Many contributors are not native English speakers: prefer clarity over
  cleverness in comments, commit messages and reviews.
* Do not expect immediate replies: contributors are in different time zones
  and have other commitments.

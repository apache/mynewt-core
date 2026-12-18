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

# Apache Mynewt Release Tools

Scripts used by the release manager to create the artifacts of an Apache
Mynewt release (mynewt-core, mynewt-nimble, mynewt-newt, mynewt-newtmgr and
mynewt-blinky). The whole procedure, including tagging and voting, is
described in the
[Release Process](https://cwiki.apache.org/confluence/spaces/MYNEWT/pages/62686233/Release+Process)
wiki page; these scripts cover creating and signing the artifacts.

| Script | Purpose |
|---|---|
| `mynewt-archive-src.sh <dst-dir> <tag> [<repo>...]` | Create the source tarballs from a release tag. |
| `mynewt-fetch-bin.sh <dst-dir> <tag> [<tool>[:<run-id>]...]` | Build the newt and newtmgr binary tarballs in GitHub Actions and download them. |
| `mynewt-sign.sh [-u <key>] <tgz>...` | Sign the tarballs and create their checksums. |

Run a script without arguments to see its full usage. None of them
overwrites existing files.

## Release candidate example

```bash
dst=~/mynewt_release/release116/rc1
tools/release/mynewt-archive-src.sh $dst mynewt_1_16_0_rc1_tag
tools/release/mynewt-archive-src.sh $dst nimble_1_11_0_rc1_tag
tools/release/mynewt-fetch-bin.sh $dst mynewt_1_16_0_rc1_tag
tools/release/mynewt-sign.sh -u <key id> $dst/*.tgz
```

The result, uploaded for the vote:

```
apache-mynewt-{core,newt,newtmgr,blinky}-1.16.0.tgz
apache-mynewt-nimble-1.11.0.tgz
apache-mynewt-{newt,newtmgr}-bin-{linux-amd64,windows-amd64,darwin-arm64}-1.16.0.tgz
```

each with `.asc` and `.sha512`.

Artifact names carry the version but not the release candidate number: the
artifacts of the candidate that passes the vote become the release as they
are, without being regenerated or modified. Use a separate directory for each
candidate.

## mynewt-archive-src.sh

Creates `apache-mynewt-<repo>-<version>.tgz` with `git archive` for each
repository. The tag (`mynewt_X_Y_Z[_rcN]_tag` or `nimble_X_Y_Z[_rcN]_tag`)
is fetched from the upstream repository into a temporary directory, so local
clones are never used: the tarball is exactly what voters get from the
pushed tag. The version in the name comes from the tag.

Without repositories given, a `mynewt_*` tag archives core, newt, newtmgr and
blinky, and a `nimble_*` tag archives nimble. `MYNEWT_GIT_BASE` changes the
upstream location (default `https://github.com/apache`).

`git archive` output depends only on the tag and the git version, so voters
can reproduce a source tarball bit for bit.

## mynewt-fetch-bin.sh

newt and newtmgr binaries are built by the "Release binaries" workflow
(`.github/workflows/release-binaries.yml`) of their repositories, for
linux-amd64, windows-amd64 and darwin-arm64. The workflow builds on native
runners, smoke tests each binary and packs
`apache-mynewt-<tool>-bin-<os>-<arch>-<version>.tgz` with the binary,
LICENSE, NOTICE, README.md and RELEASE_NOTES.md. Signing is never done in CI.

The script starts the workflow for the tag in both repositories, waits for
it, checks that the run is a successful run of that workflow from master and
downloads the tarballs. The build info embedded in every binary must name
the commit of the pushed tag, the expected OS and architecture and a clean
tree. To download from a run that already exists instead of starting a new
one, pass `<tool>:<run-id>`, e.g. `newt:12345678`.

## mynewt-sign.sh

Signs any of the tarballs above. Before signing anything it checks every
file: the name, a top directory matching it, LICENSE and NOTICE, no existing
`.asc` or `.sha512`, and for binary tarballs exactly one executable (mode
755) next to documents (mode 644). It then creates for each file:

- `<file>.tgz.asc`: ASCII armored detached signature,
- `<file>.tgz.sha512`: SHA-512 checksum in `sha512sum` format, which can be
  checked with `sha512sum -c <file>.tgz.sha512`.

`-u <key>` (or `MYNEWT_SIGN_KEY`) selects the signing key, which must match
exactly one secret key; every signature is checked to be made by it. Without
a key gpg's default key is used, and all files must be signed by the same
key. The key must be in the project
[KEYS](https://downloads.apache.org/mynewt/KEYS) file.

## Requirements

- POSIX shell, git, tar, gzip, gpg (`gpg2` is used if installed; `GPG`
  selects another binary).
- `mynewt-fetch-bin.sh`: [gh](https://cli.github.com/), logged in to an
  account allowed to run workflows in apache/mynewt-newt and
  apache/mynewt-newtmgr, and `go` to read the build info of the binaries.

To use the scripts from anywhere, link them into a directory on `PATH`, e.g.
`ln -s "$PWD"/tools/release/mynewt-*.sh ~/bin/`.

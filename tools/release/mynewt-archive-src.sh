#!/bin/sh
#
# Licensed to the Apache Software Foundation (ASF) under one
# or more contributor license agreements.  See the NOTICE file
# distributed with this work for additional information
# regarding copyright ownership.  The ASF licenses this file
# to you under the Apache License, Version 2.0 (the
# "License"); you may not use this file except in compliance
# with the License.  You may obtain a copy of the License at
#
#   http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing,
# software distributed under the License is distributed on an
# "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY
# KIND, either express or implied.  See the License for the
# specific language governing permissions and limitations
# under the License.
#

# Create Apache Mynewt source release tarballs from a release (candidate)
# tag. The tag is fetched from the upstream repository, never taken from
# a local clone, so the tarball is exactly what voters can reproduce.
# Signing is done separately with mynewt-sign.sh.

set -eu

scriptname="$(basename "$0")"
git_base="${MYNEWT_GIT_BASE:-https://github.com/apache}"

print_usage() {
    cat <<-EOS
usage: $scriptname <dst-dir> <tag> [<repo>...]

  <tag>   mynewt_X_Y_Z[_rcN]_tag or nimble_X_Y_Z[_rcN]_tag
  <repo>  core, nimble, newt, newtmgr or blinky; default: nimble for a
          nimble tag, core newt newtmgr blinky for a mynewt tag

  The tag is fetched from \$MYNEWT_GIT_BASE/mynewt-<repo>.git
  (default: https://github.com/apache).

  example:
      $scriptname ~/mynewt_release/release116/rc1 mynewt_1_16_0_rc1_tag
      $scriptname ~/mynewt_release/release116/rc1 nimble_1_11_0_rc1_tag

  creates e.g.:
      ~/mynewt_release/release116/rc1/apache-mynewt-core-1.16.0.tgz
EOS
}

usage_err() {
    printf "* error: %s\n\n" "$1" >&2
    print_usage >&2
    exit 1
}

err() {
    printf "* error: %s\n" "$1" >&2
    exit 1
}

if [ $# -lt 2 ]
then
    usage_err "Missing arguments"
fi

dstdir=$1
tag=$2
shift 2

# The version comes from the tag, so the file name cannot disagree with it.
version=$(printf '%s\n' "$tag" |
          sed -nE 's/^(mynewt|nimble)_([0-9]+)_([0-9]+)_([0-9]+)(_rc[0-9]+)?_tag$/\2.\3.\4/p')
if [ -z "$version" ]
then
    usage_err "Not a release tag: $tag"
fi

case "$tag" in
    nimble_*) tagkind=nimble ;;
    *)        tagkind=mynewt ;;
esac

if [ $# -eq 0 ]
then
    if [ "$tagkind" = nimble ]
    then
        set -- nimble
    else
        set -- core newt newtmgr blinky
    fi
fi

# Check everything before creating anything.
for repo
do
    case "$repo" in
        nimble)
            [ "$tagkind" = nimble ] ||
                usage_err "nimble is released with a nimble_* tag, not $tag" ;;
        core|newt|newtmgr|blinky)
            [ "$tagkind" = mynewt ] ||
                usage_err "$repo is released with a mynewt_* tag, not $tag" ;;
        *)
            usage_err "Unknown repository: $repo" ;;
    esac

    name="apache-mynewt-$repo-$version"
    for f in "$dstdir/$name.tgz" "$dstdir/$name.tgz.asc" \
             "$dstdir/$name.tgz.sha512"
    do
        if [ -e "$f" ]
        then
            err "Already exists, not overwriting: $f"
        fi
    done
done

tmpdir=$(mktemp -d "${TMPDIR:-/tmp}/mynewt-archive-src.XXXXXXXXXX")
trap 'rm -rf "$tmpdir"' EXIT
trap 'exit 1' INT TERM

git --version
for repo
do
    url="$git_base/mynewt-$repo.git"
    name="apache-mynewt-$repo-$version"
    gitdir="$tmpdir/$repo.git"

    printf "\n* %s: %s from %s\n" "$name" "$tag" "$url"

    # Fetch exactly refs/tags/<tag>: a branch or anything else with the
    # same name cannot be picked up instead.
    git init --quiet --bare "$gitdir"
    if ! git -C "$gitdir" fetch --quiet --depth 1 --no-tags "$url" \
            "refs/tags/$tag:refs/tags/$tag"
    then
        err "Tag $tag not found in $url"
    fi

    commit=$(git -C "$gitdir" rev-parse "refs/tags/$tag^{commit}")
    printf "  commit: %s\n" "$commit"

    git -C "$gitdir" archive --format tgz --prefix "$name/" \
        --output "$tmpdir/$name.tgz" "refs/tags/$tag"
done

# Move into place only after all archives were created.
mkdir -p "$dstdir"
printf "\n"
for repo
do
    name="apache-mynewt-$repo-$version"
    if [ -e "$dstdir/$name.tgz" ]
    then
        err "Already exists, not overwriting: $dstdir/$name.tgz"
    fi
    mv "$tmpdir/$name.tgz" "$dstdir/$name.tgz"
    printf "created %s\n" "$dstdir/$name.tgz"
done

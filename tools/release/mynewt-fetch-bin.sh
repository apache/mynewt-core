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

# Build the newt and newtmgr convenience binaries for a release (candidate)
# tag with the "Release binaries" GitHub workflow, download the tarballs
# and verify that every binary was built from the tag's commit.
# Signing is done separately with mynewt-sign.sh.
#
# Needs gh (authenticated, with permission to run workflows in the
# apache/mynewt-* repositories), git and go (to read the build info
# embedded in the binaries).

set -eu

scriptname="$(basename "$0")"
gh_org="${MYNEWT_GH_ORG:-apache}"
workflow=release-binaries.yml
workflow_name="Release binaries"
platforms="linux-amd64 windows-amd64 darwin-arm64"

print_usage() {
    cat <<-EOS
usage: $scriptname <dst-dir> <tag> [<tool>[:<run-id>]...]

  <tag>     mynewt_X_Y_Z[_rcN]_tag
  <tool>    newt or newtmgr; default: both
  <run-id>  download from this existing workflow run instead of
            starting a new one

  example:
      $scriptname ~/mynewt_release/release116/rc1 mynewt_1_16_0_rc1_tag
      $scriptname ~/mynewt_release/release116/rc1 mynewt_1_16_0_rc1_tag \\
          newt:12345678 newtmgr

  creates e.g.:
      ~/mynewt_release/release116/rc1/apache-mynewt-newt-bin-linux-amd64-1.16.0.tgz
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

version=$(printf '%s\n' "$tag" |
          sed -nE 's/^mynewt_([0-9]+)_([0-9]+)_([0-9]+)(_rc[0-9]+)?_tag$/\1.\2.\3/p')
if [ -z "$version" ]
then
    usage_err "Not a mynewt release tag: $tag"
fi

if [ $# -eq 0 ]
then
    set -- newt newtmgr
fi

for cmd in gh git go
do
    if ! command -v "$cmd" > /dev/null 2>&1
    then
        err "$cmd not found"
    fi
done

# Check everything before starting any workflow.
seen=" "
for arg
do
    tool=${arg%%:*}
    case "$tool" in
        newt|newtmgr) ;;
        *) usage_err "Unknown tool: $tool" ;;
    esac
    case "$seen" in
        *" $tool "*) usage_err "Tool given twice: $tool" ;;
    esac
    seen="$seen$tool "
    case "$arg" in
        *:*)
            runid=${arg#*:}
            case "$runid" in
                ''|*[!0-9]*) usage_err "Invalid run id: $arg" ;;
            esac
            ;;
    esac

    for plat in $platforms
    do
        name="apache-mynewt-$tool-bin-$plat-$version"
        for f in "$dstdir/$name.tgz" "$dstdir/$name.tgz.asc" \
                 "$dstdir/$name.tgz.sha512"
        do
            if [ -e "$f" ]
            then
                err "Already exists, not overwriting: $f"
            fi
        done
    done
done

tmpdir=$(mktemp -d "${TMPDIR:-/tmp}/mynewt-fetch-bin.XXXXXXXXXX")
trap 'rm -rf "$tmpdir"' EXIT
trap 'exit 1' INT TERM

# Resolve the tag's commit in the upstream repository; the binaries must
# have been built from it.
for arg
do
    tool=${arg%%:*}
    url="https://github.com/$gh_org/mynewt-$tool.git"
    refs=$(git ls-remote "$url" "refs/tags/$tag" "refs/tags/$tag^{}")
    # The peeled entry (^{}) is the commit of an annotated tag.
    commit=$(printf '%s\n' "$refs" | awk -v r="refs/tags/$tag^{}" '$2 == r { print $1 }')
    if [ -z "$commit" ]
    then
        commit=$(printf '%s\n' "$refs" | awk -v r="refs/tags/$tag" '$2 == r { print $1 }')
    fi
    if [ -z "$commit" ]
    then
        err "Tag $tag not found in $url"
    fi
    printf "%s: %s is %s\n" "$tool" "$tag" "$commit"
    printf '%s\n' "$commit" > "$tmpdir/$tool.commit"
done

# Start the workflows first so that they run in parallel.
for arg
do
    tool=${arg%%:*}
    repo="$gh_org/mynewt-$tool"
    case "$arg" in
        *:*)
            runid=${arg#*:}
            ;;
        *)
            printf "\n* %s: starting %s for %s\n" "$tool" "$workflow" "$tag"
            out=$(gh workflow run "$workflow" -R "$repo" --ref master \
                  -f ref="$tag" 2>&1) || err "Cannot start workflow: $out"
            printf '%s\n' "$out"
            runid=$(printf '%s\n' "$out" |
                    sed -nE 's,.*/actions/runs/([0-9]+).*,\1,p' | tail -n 1)
            if [ -z "$runid" ]
            then
                err "No run id in gh output (gh too old?): $out"
            fi
            ;;
    esac
    printf '%s\n' "$runid" > "$tmpdir/$tool.runid"
done

for arg
do
    tool=${arg%%:*}
    repo="$gh_org/mynewt-$tool"
    runid=$(cat "$tmpdir/$tool.runid")
    commit=$(cat "$tmpdir/$tool.commit")
    artifact="apache-mynewt-$tool-bin-$version"

    printf "\n* %s: waiting for run %s\n" "$tool" "$runid"
    if ! gh run watch "$runid" -R "$repo" --exit-status --compact \
            --interval 30 > /dev/null
    then
        err "Run failed: https://github.com/$repo/actions/runs/$runid"
    fi

    info=$(gh run view "$runid" -R "$repo" \
           --json workflowName,event,headBranch,conclusion \
           -q '"\(.workflowName)|\(.event)|\(.headBranch)|\(.conclusion)"')
    if [ "$info" != "$workflow_name|workflow_dispatch|master|success" ]
    then
        err "Run $runid is not a successful $workflow_name run from master: $info"
    fi

    printf "* %s: downloading %s\n" "$tool" "$artifact"
    mkdir "$tmpdir/$tool"
    gh run download "$runid" -R "$repo" -n "$artifact" -D "$tmpdir/$tool"

    # Exactly the expected tarballs, nothing else.
    expected=$(for plat in $platforms
               do
                   echo "apache-mynewt-$tool-bin-$plat-$version.tgz"
               done | sort)
    got=$(cd "$tmpdir/$tool" &&
          find . -mindepth 1 -maxdepth 1 | sed 's,^\./,,' | sort)
    if [ "$got" != "$expected" ]
    then
        printf "expected:\n%s\ngot:\n%s\n" "$expected" "$got" >&2
        err "Unexpected files in artifact $artifact of run $runid"
    fi

    # Check the build info embedded in each binary.
    for plat in $platforms
    do
        name="apache-mynewt-$tool-bin-$plat-$version"
        goos=${plat%-*}
        goarch=${plat#*-}
        exe=$tool
        if [ "$goos" = windows ]
        then
            exe=$tool.exe
        fi

        mkdir "$tmpdir/$tool/x-$plat"
        tar -xzf "$tmpdir/$tool/$name.tgz" -C "$tmpdir/$tool/x-$plat"
        bin="$tmpdir/$tool/x-$plat/$name/$exe"
        if [ ! -f "$bin" ]
        then
            err "$name.tgz has no $name/$exe"
        fi

        buildinfo=$(go version -m "$bin")
        for want in "GOOS=$goos" "GOARCH=$goarch" "vcs.revision=$commit" \
                    "vcs.modified=false"
        do
            if ! printf '%s\n' "$buildinfo" |
                    grep -qE "^[[:space:]]+build[[:space:]]+$want\$"
            then
                printf '%s\n' "$buildinfo" >&2
                err "$name/$exe: build info lacks $want"
            fi
        done
        printf "  %s: %s %s/%s OK\n" "$name.tgz" "$commit" "$goos" "$goarch"
    done
done

# Move into place only after everything was verified.
mkdir -p "$dstdir"
printf "\n"
for arg
do
    tool=${arg%%:*}
    for plat in $platforms
    do
        name="apache-mynewt-$tool-bin-$plat-$version"
        if [ -e "$dstdir/$name.tgz" ]
        then
            err "Already exists, not overwriting: $dstdir/$name.tgz"
        fi
        mv "$tmpdir/$tool/$name.tgz" "$dstdir/$name.tgz"
        printf "created %s\n" "$dstdir/$name.tgz"
    done
done

printf "\nnext: mynewt-sign.sh %s/apache-mynewt-*-bin-*-%s.tgz\n" \
    "$dstdir" "$version"

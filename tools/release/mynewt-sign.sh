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

# Sign Apache Mynewt release tarballs: source tarballs created by
# mynewt-archive-src.sh and binary tarballs downloaded by
# mynewt-fetch-bin.sh. All files are checked before any is signed.

set -eu

scriptname="$(basename "$0")"

print_usage() {
    cat <<-EOS
usage: $scriptname [-u <key>] <tgz-file>...

  -u <key>  signing key (key id, fingerprint or user id), must match
            exactly one secret key; default: \$MYNEWT_SIGN_KEY, or
            gpg's default key if that is not set either

  example:
      $scriptname -u 130387AC5F0AFE3F ~/mynewt_release/release116/rc1/*.tgz

  creates for each <file>.tgz:
      <file>.tgz.asc     ASCII armored detached signature
      <file>.tgz.sha512  SHA-512 checksum, sha512sum format

  Every signature is checked to be made by the selected key (without a
  key: all by the same key). \$GPG selects the gpg binary (default: gpg2
  if installed, else gpg).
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

if [ -z "${GPG:-}" ]
then
    if command -v gpg2 > /dev/null 2>&1
    then
        GPG=gpg2
    else
        GPG=gpg
    fi
fi

if command -v sha512sum > /dev/null 2>&1
then
    sha512() { sha512sum "$@"; }
else
    sha512() { shasum -a 512 "$@"; }
fi

key="${MYNEWT_SIGN_KEY:-}"
while getopts "u:h" opt
do
    case "$opt" in
        u) key=$OPTARG ;;
        h) print_usage; exit 0 ;;
        *) usage_err "Invalid option" ;;
    esac
done
shift $((OPTIND - 1))

if [ $# -lt 1 ]
then
    usage_err "No files given"
fi

# Resolve the key to the fingerprint of exactly one secret (primary) key.
keyfpr=""
if [ -n "$key" ]
then
    keyfpr=$("$GPG" --batch --with-colons --list-secret-keys -- "$key" \
             2> /dev/null |
             awk -F: '/^sec:/ { want = 1; next }
                      want && /^fpr:/ { print $10; want = 0 }')
    case "$keyfpr" in
        "")
            err "No secret key matches: $key" ;;
        *"
"*)
            printf '%s\n' "$keyfpr" >&2
            err "More than one secret key matches: $key" ;;
    esac
    printf "signing key: %s\n" "$keyfpr"
fi

gpg_sign() {
    if [ -n "$keyfpr" ]
    then
        "$GPG" --local-user "$keyfpr" "$@"
    else
        "$GPG" "$@"
    fi
}

# Check everything first so that nothing is signed if one file is bad.
for tgzpath
do
    tgzfile="$(basename "$tgzpath")"
    name="${tgzfile%.tgz}"

    case "$tgzfile" in
        apache-mynewt-*.tgz) ;;
        *) usage_err "Not an apache-mynewt-*.tgz file: $tgzpath" ;;
    esac

    if [ ! -f "$tgzpath" ]
    then
        err "File not found: $tgzpath"
    fi

    for f in "$tgzpath.asc" "$tgzpath.sha512"
    do
        if [ -e "$f" ]
        then
            err "Already exists, not overwriting: $f"
        fi
    done

    if ! gzip -t "$tgzpath"
    then
        err "Corrupted archive: $tgzpath"
    fi

    # Everything must be in a top directory named like the archive, and
    # LICENSE and NOTICE must be there. Plain listing: one path per line.
    paths=$(tar -tzf "$tgzpath")
    if ! printf '%s\n' "$paths" | awk -v top="$name/" '
            index($0, top) != 1 { exit 1 }'
    then
        err "Files outside $name/ in: $tgzpath"
    fi
    for f in LICENSE NOTICE
    do
        if ! printf '%s\n' "$paths" | grep -qxF "$name/$f"
        then
            err "$f missing in: $tgzpath"
        fi
    done

    # A binary tarball must hold exactly one executable (newt or newtmgr,
    # mode 755, .exe for windows only) and otherwise documents (mode 644).
    case "$name" in
        *-bin-windows-*) exe='[.]exe' ;;
        *-bin-*)         exe='' ;;
        *)               continue ;;
    esac
    listing=$(tar -tvzf "$tgzpath")
    if ! printf '%s\n' "$listing" | awk -v exe="$exe" '
            /^d/ { next }
            {
                base = $NF
                sub(".*/", "", base)
                if (base ~ ("^newt(mgr)?" exe "$")) {
                    if ($1 != "-rwxr-xr-x") bad = 1
                    nbin++
                } else if ($1 != "-rw-r--r--") {
                    bad = 1
                }
            }
            END { exit (bad || nbin != 1) }'
    then
        printf '%s\n' "$listing" >&2
        err "Unexpected content or file mode in: $tgzpath"
    fi
done

for tgzpath
do
    tgzfile="$(basename "$tgzpath")"
    dstdir="$(dirname "$tgzpath")"

    printf "\n* %s\n" "$tgzpath"

    # Create ASCII armored detached signature.
    if ! gpg_sign --armor --output "$tgzpath.asc" --detach-sig "$tgzpath"
    then
        rm -f "$tgzpath.asc"
        err "Signing failed: $tgzpath"
    fi

    # Create checksum; cd to target directory so that it holds only the
    # file name and can be checked with "sha512sum -c".
    (
        cd "$dstdir"
        sha512 "$tgzfile" > "$tgzfile.sha512"
        sha512 -c "$tgzfile.sha512"
    )

    # Verify signature and check which key made it: the selected key, or
    # without one the same key for all files. VALIDSIG ends with the
    # fingerprint of the primary key, also when a subkey signed.
    # A file failing the check gets no signature and checksum at all.
    status=$("$GPG" --status-fd 1 --verify "$tgzpath.asc" "$tgzpath") ||
        status=""
    sigfpr=$(printf '%s\n' "$status" |
             awk '$1 == "[GNUPG:]" && $2 == "VALIDSIG" { print $NF }')
    if [ -z "$sigfpr" ]
    then
        rm -f "$tgzpath.asc" "$tgzpath.sha512"
        err "No valid signature for: $tgzpath"
    fi
    if [ -z "$keyfpr" ]
    then
        keyfpr=$sigfpr
        printf "signing key (gpg default): %s\n" "$keyfpr"
    elif [ "$sigfpr" != "$keyfpr" ]
    then
        rm -f "$tgzpath.asc" "$tgzpath.sha512"
        err "$tgzpath was signed by $sigfpr, expected $keyfpr"
    fi
done

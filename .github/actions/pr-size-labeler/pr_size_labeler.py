#!/usr/bin/env python3
#
# Licensed to the Apache Software Foundation (ASF) under one
# or more contributor license agreements.  See the NOTICE file
# distributed with this work for additional information
# regarding copyright ownership.  The ASF licenses this file
# to you under the Apache License, Version 2.0 (the
# "License"); you may not use this file except in compliance
# with the License.  You may obtain a copy of the License at
#
#  http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing,
# software distributed under the License is distributed on an
# "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY
# KIND, either express or implied.  See the License for the
# specific language governing permissions and limitations
# under the License.
#

"""
Sets size label on pull requests given by number as arguments, based on
number of changed lines (additions + deletions). Files deleted by pull
request are not counted. Uses gh tool, repository is taken from
GITHUB_REPOSITORY and token from GH_TOKEN environment variables.
"""

import json
import os
import subprocess
import sys
from urllib.parse import quote

# Pull request gets first label with size below limit, XL_LABEL otherwise
SIZE_LABELS = [
    ("size/xs", 10),
    ("size/s", 100),
    ("size/m", 500),
    ("size/l", 1000),
]
XL_LABEL = "size/xl"

# Maximum page size of GitHub API
FILES_PER_PAGE = 100

REPO = os.environ.get("GITHUB_REPOSITORY", "")


def gh(*args):
    """Runs gh command, returns its output"""
    return subprocess.run(["gh", *args], check=True, capture_output=True,
                          text=True).stdout


def error(message):
    print(f"::error::{message}")


def pull_size(number):
    """Returns number of changed lines, counted only up to xl size"""
    xl_size = SIZE_LABELS[-1][1]
    size = 0
    page = 1

    while True:
        files = json.loads(gh("api", f"repos/{REPO}/pulls/{number}/files"
                              f"?per_page={FILES_PER_PAGE}&page={page}"))
        size += sum(f["additions"] + f["deletions"] for f in files
                    if f["status"] != "removed")

        # Shorter page is the last one, remaining files can't change xl
        if len(files) < FILES_PER_PAGE or size >= xl_size:
            return size

        page += 1


def size_label(size):
    for label, limit in SIZE_LABELS:
        if size < limit:
            return label

    return XL_LABEL


def update_label(number):
    issue = f"repos/{REPO}/issues/{number}"
    size = pull_size(number)
    label = size_label(size)
    print(f"#{number}: {size} changed lines")

    labels = gh("api", f"{issue}/labels", "--jq", ".[].name").splitlines()

    # Label names are case insensitive, repository may use e.g. size/XS
    # Any label change updates pull request, so change only what's needed
    if label not in [l.lower() for l in labels]:
        gh("api", "-X", "POST", f"{issue}/labels", "-f", f"labels[]={label}")
        print(f"#{number}: added '{label}' label")

    other_labels = {l for l, _ in SIZE_LABELS} | {XL_LABEL}
    other_labels.discard(label)
    for old in labels:
        if old.lower() in other_labels:
            gh("api", "-X", "DELETE",
               f"{issue}/labels/{quote(old, safe='')}")
            print(f"#{number}: removed '{old}' label")


def main():
    errors = 0

    # Error in one pull request doesn't block processing of others
    for number in sys.argv[1:]:
        try:
            update_label(number)
        except subprocess.CalledProcessError as e:
            error(f"#{number}: {e.stderr.strip()}")
            errors += 1

    if errors:
        sys.exit(f"{errors} error(s) occurred")


if __name__ == "__main__":
    main()

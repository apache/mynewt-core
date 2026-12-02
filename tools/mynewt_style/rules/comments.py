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

"""Comment rules."""

import re
from collections import Counter

from mynewt_style import FileContext, Rule, register_rule
from mynewt_style.cparse import ATTRIBUTE_WORDS, find_matching


# Doxygen openers (/**, /*!, /**<, /*!< and ///, //!, ///<, //!<), but not
# '/**/' or '/***' banners.
_DOXYGEN_C_RE = re.compile(r"^/\*[*!]<?(?![*/])\s*")
_DOXYGEN_CPP_RE = re.compile(r"^//[/!]<?(?!/)\s*")


def _plain(comment: str) -> str:
    """
    A comment moved to a line of its own no longer documents the item it was
    next to (and one taken out of a '//' comment never documented anything),
    so it loses its doxygen marker: '/**< foo */' -> '/* foo */'.
    """
    comment = _DOXYGEN_CPP_RE.sub("// ", comment)
    return _DOXYGEN_C_RE.sub("/* ", comment)


_RECORD_RE = re.compile(r"\b(?:struct|union|enum)\b")
_IDENT_RE = re.compile(r"[A-Za-z_]\w*")
_COMMENT_START_RE = re.compile(r"/\*|//")
_TRAILING_RE = re.compile(r"/\*(?:(?!\*/).)*\*/\s*|//.*")


def _record_bodies(ctx: FileContext):
    """
    (first line, last line, closing brace line) of the body of every struct,
    union and enum definition, nested and local ones included; the body is
    the lines between the opening and the closing brace (first > last when
    there are none).
    """
    code = ctx.code_nopp
    out = []
    for m in _RECORD_RE.finditer(code):
        i = m.end()
        prev = ""
        while i < len(code):
            if code[i].isspace():
                i += 1
            elif code[i] == "(" and prev in ATTRIBUTE_WORDS:
                close = find_matching(code, i)
                if close is None:
                    break
                i, prev = close + 1, ""
            elif (ident := _IDENT_RE.match(code, i)):
                i, prev = ident.end(), ident.group(0)
            else:
                break
        if i >= len(code) or code[i] != "{":
            continue
        close = find_matching(code, i)
        if close is None:
            continue
        close_line = ctx.line_col(close)[0]
        out.append((ctx.line_col(i)[0] + 1, close_line - 1, close_line))
    return out


def _trailing_comment(ctx: FileContext, ln: int):
    """Start column of the one-line comment ending line ln after code, or None."""
    if ln not in ctx.comment_lines or ln in ctx.pp_lines:
        return None
    raw = ctx.lines[ln - 1].rstrip("\r")
    code = ctx.code_lines[ln - 1]
    # The first comment on the line. String contents are blanked in 'code'
    # but their quotes are kept, so '/*' in a string has an odd number of
    # quotes before it.
    start = next((m.start() for m in _COMMENT_START_RE.finditer(raw)
                  if code[m.start()] == " " and code[:m.start()].count('"') % 2 == 0), None)
    if start is None or code[start:].strip() or not code[:start].strip():
        return None
    if not _TRAILING_RE.fullmatch(raw, start):
        return None  # more than one comment, or one going on to the next line
    return start


def _cpp_comments(ctx: FileContext):
    """(line, 0-based column) of each '//' comment."""
    return [ctx.line_col(off) for off in ctx.masked.line_comments]


@register_rule
class NoCppComments(Rule):
    name = "no-cpp-comments"
    category = "comments"
    summary = "Use /* C style */ comments, not // C++ style."
    explanation = """
        CODING_STANDARDS.md: "No C++ style comments allowed."

        Bad:   rc = 0; // reset
        Good:  rc = 0; /* reset */

        The fix rewrites each '//' comment into a '/* ... */' comment on the
        same line. A '/* ... */' comment inside the '//' one would nest, so it
        is moved to its own line above first:

            // foo() /* foo */      ->      /* foo */
                                            /* foo() */

        A moved doxygen comment (/**, /*!, /**<, /*!<) becomes a plain one,
        as it no longer documents what it was next to:

            // foo(); /**< bar */   ->      /* bar */
                                            /* foo(); */
    """
    fixable = True

    def check(self, ctx: FileContext):
        return [self.violation(ctx, ln, col + 1, "C++ style '//' comment")
                for ln, col in _cpp_comments(ctx)]

    def fix(self, ctx: FileContext):
        found = list(_cpp_comments(ctx))
        if not found:
            return None
        lines = ctx.content.split("\n")
        for ln, col in reversed(found):
            line = lines[ln - 1]
            eol = "\r" if line.endswith("\r") else ""
            body = line[col + 2:len(line) - len(eol)].rstrip()
            if body.endswith("\\"):
                continue  # '// ... \' continues the comment; leave it to a human
            # C comments inside the '//' one would nest: move them above.
            inner = [_plain(m.strip()) for m in re.findall(r"/\*.*?\*/", body)]
            text = re.sub(r"\s*/\*.*?\*/\s*", " ", body).strip()
            text = text.replace("*/", "* /").replace("/*", "/ *")
            code = line[:col]
            indent = code[:len(code) - len(code.lstrip())] if code.strip() else code
            if not text and inner:
                comment = inner.pop()
            else:
                comment = f"/* {text} */" if text else "/* */"
            lines[ln - 1:ln] = [indent + c + eol for c in inner] + [code + comment + eol]
        new = "\n".join(lines)
        return new if new != ctx.content else None


@register_rule
class CommentPlacement(Rule):
    name = "comment-placement"
    category = "comments"
    summary = "Inside functions, comments go on their own line above the code."
    explanation = """
        CODING_STANDARDS.md: "When using a single line comment, put it above
        the line of code that you intend to comment".

            Good:                           Bad:
                /* check variable */            if (a) { /* check variable */
                if (a) {

        Applies inside function bodies only; trailing comments on struct
        members, enum values and #defines are fine, also in a struct or enum
        defined inside a function (see member-comment-alignment), as is one
        on the line closing such a type ('} state = ST_IDLE; /* state */').
        Tool directives (mynewt-format: ...), fall-through markers and other
        'keep_patterns' stay where they are. The fix moves the comment to its
        own line above, at the same indentation; a doxygen comment there
        becomes a plain one ('x = 1; /**< one */' -> '/* one */').
    """
    fixable = True
    options = {"keep_patterns": [r"mynewt-format:", r"fall[s\- ]*thr(ough|u)", r"NOTREACHED",
                                 r"NOLINT"]}

    def _trailing(self, ctx: FileContext):
        """(line, comment_start_col, comment_text) of trailing one-line comments."""
        import re
        keep = [re.compile(p, re.I) for p in self.opts["keep_patterns"]]
        spans = []
        for _sig, open_, close in ctx.function_bodies:
            spans.append((ctx.line_col(open_)[0], ctx.line_col(close)[0]))
        if not spans:
            return []
        records = _record_bodies(ctx)
        out = []
        for ln in sorted(ctx.comment_lines):
            if ln in ctx.pp_lines or not any(a < ln < b for a, b in spans):
                continue
            if any(a <= ln <= b or ln == end for a, b, end in records):
                continue  # struct member, enum value or '} name;' ending the type
            raw = ctx.lines[ln - 1].rstrip("\r")
            code = ctx.code_lines[ln - 1]
            first = len(code) - len(code.lstrip())
            if not code.strip():
                continue  # comment-only line (or part of a multi-line comment)
            m = re.search(r"/\*.*?\*/\s*$|//.*$", raw)
            if not m or code[m.start():].strip() or m.start() < first:
                continue  # comment not at the end, or not on this line alone
            if not raw[:m.start()].strip():
                continue
            # Comment must start and end on this line.
            if code[m.start():m.start() + 2] != "  ":
                continue
            text = m.group(0).strip()
            if any(k.search(text) for k in keep):
                continue
            out.append((ln, m.start(), text))
        return out

    def check(self, ctx: FileContext):
        return [self.violation(ctx, ln, col + 1, "trailing comment; put it on its own line "
                                                 "above the code")
                for ln, col, _ in self._trailing(ctx)]

    def fix(self, ctx: FileContext):
        found = self._trailing(ctx)
        if not found:
            return None
        lines = ctx.content.split("\n")
        for ln, col, text in sorted(found, reverse=True):
            if text.startswith("//") and ("/*" in text or "*/" in text):
                continue  # would nest; no-cpp-comments splits it up first
            line = lines[ln - 1]
            eol = "\r" if line.endswith("\r") else ""
            indent = line[:len(line) - len(line.lstrip())]
            text = _plain(text)
            if text.startswith("//"):
                text = "/* " + text[2:].strip() + " */"
            lines[ln - 1:ln] = [indent + text + eol, line[:col].rstrip() + eol]
        return "\n".join(lines)


@register_rule
class MemberCommentAlignment(Rule):
    name = "member-comment-alignment"
    category = "comments"
    summary = "Trailing comments of neighbouring struct members and enum values are aligned."
    explanation = """
        Struct and union members and enum values may have a comment at the
        end of the line (a C comment, see no-cpp-comments). Comments on
        consecutive lines of one struct, union or enum start in the same
        column:

            Good:                               Bad:
                enum bail {                         enum bail {
                    bail_none = 0,  /* none */          bail_none = 0, /* none */
                    bail_eof,       /* EOF */           bail_eof, /* EOF */
                    bail_err        /* error */         bail_err        /* error */
                };                                  };

        A line without a trailing comment, a blank line or a comment line
        ends the group. The column is the one most of the comments use (the
        rightmost on a tie), moved right if the longest member needs it.
        If that would push a line over max_line_length, the group is
        reported but not fixed.
    """
    fixable = True

    def _plan(self, ctx: FileContext):
        """(line, comment column, target column or None) to change."""
        tw = int(ctx.settings["tab_width"])
        max_len = int(ctx.settings["max_line_length"])
        records = _record_bodies(ctx)
        # Each line belongs to the innermost body containing it.
        owner = {}
        for rec in sorted(records, key=lambda r: r[1] - r[0], reverse=True):
            for ln in range(rec[0], rec[1] + 1):
                owner[ln] = rec
        runs, cur, prev = [], [], None
        for ln in sorted(owner):
            col = _trailing_comment(ctx, ln)
            if col is None or not cur or prev != (ln - 1, owner[ln]):
                if len(cur) > 1:
                    runs.append(cur)
                cur = []
            if col is not None:
                raw = ctx.lines[ln - 1].rstrip("\r")
                cur.append((ln, col, len(raw[:col].rstrip().expandtabs(tw)),
                            len(raw[:col].expandtabs(tw)), len(raw[col:].expandtabs(tw))))
            prev = (ln, owner[ln])
        if len(cur) > 1:
            runs.append(cur)
        plan = []
        for run in runs:
            cols = Counter(c[3] for c in run)
            if len(cols) == 1:
                continue
            best = max(cols.items(), key=lambda kv: (kv[1], kv[0]))[0]
            target = max(best, max(c[2] for c in run) + 1)
            if target + max(c[4] for c in run) > max_len:
                target = None
            plan.extend((ln, col, target, vcol) for ln, col, _, vcol, _ in run
                        if target is None or vcol != target)
        return plan

    def check(self, ctx: FileContext):
        out = []
        for ln, col, target, _ in self._plan(ctx):
            if target is None:
                out.append(self.violation(ctx, ln, col + 1,
                                          "trailing comments of neighbouring members are not "
                                          "aligned (aligning them would exceed the line limit)",
                                          fixable=False))
            else:
                out.append(self.violation(ctx, ln, col + 1,
                                          f"trailing comment not aligned with its neighbours "
                                          f"(column {target + 1})"))
        return out

    def fix(self, ctx: FileContext):
        lines = ctx.content.split("\n")
        changed = False
        for ln, col, target, _ in self._plan(ctx):
            raw = lines[ln - 1]
            if target is None or "\t" in raw[:col]:
                continue  # tabs: let no-tabs normalise the line first
            code = raw[:col].rstrip()
            new = code + " " * (target - len(code)) + raw[col:]
            if new != raw:
                lines[ln - 1] = new
                changed = True
        return "\n".join(lines) if changed else None

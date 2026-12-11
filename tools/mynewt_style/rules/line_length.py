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

"""Line length."""

import re

from mynewt_style import FileContext, Rule, register_rule
from mynewt_style.cparse import find_matching
from mynewt_style.wrap import wrap_line, wrap_lines


@register_rule
class LineLength(Rule):
    name = "line-length"
    category = "layout"
    summary = "Lines up to 80 columns are preferred, over 100 are errors."
    explanation = """
        Keep lines at or below settings.target_line_length (80). Going up to
        settings.max_line_length (100) is allowed when the author chose it,
        e.g. because breaking the line would hurt readability. Longer lines
        are errors and are wrapped back to 80 columns.

        Lines matching one of 'ignore_patterns' (URLs, #include lines by
        default) are exempt because they cannot be broken sensibly.

        The fix wraps over-long code lines after the last ',' / '&&' / '||'
        that fits, aligning the rest the way the code base already does:

            rc = ble_gattc_write_flat(conn_handle, attr_handle, value, len,
                                      ble_gattc_write_cb, NULL);

        Comments, string literals and macros are never rewrapped; if no safe
        break point exists the line is left for you to shorten.

        The fix wraps to 80 columns; only if no break point fits there does it
        settle for 100.

        With 'report_target = true', lines between target and max are reported
        as warnings: shown, but they only fail the run with -W.
    """
    fixable = True
    options = {
        "report_target": True,
        "ignore_patterns": [r"https?://", r"^\s*#\s*include\b"],
    }

    def _ignored(self, line: str) -> bool:
        return any(re.search(p, line) for p in self.opts["ignore_patterns"])

    def check(self, ctx: FileContext):
        hard = int(ctx.settings["max_line_length"])
        soft = int(ctx.settings["target_line_length"])
        out = []
        for ln, raw in enumerate(ctx.lines, 1):
            line = raw.rstrip("\r")
            n = len(line)
            if n <= soft or self._ignored(line):
                continue
            if n > hard:
                fixable = any(wrap_line(ctx, ln, n) for n in (soft, hard))
                out.append(self.violation(ctx, ln, hard + 1,
                                          f"line is {n} characters (max {hard})", fixable))
            elif self.opts["report_target"]:
                v = self.violation(ctx, ln, soft + 1,
                                   f"line is {n} characters (target {soft}, max {hard})", False)
                v.severity = "warning"
                out.append(v)
        return out

    def fix(self, ctx: FileContext):
        hard = int(ctx.settings["max_line_length"])
        soft = int(ctx.settings["target_line_length"])
        targets = [ln for ln, raw in enumerate(ctx.lines, 1)
                   if len(raw.rstrip("\r")) > hard and not self._ignored(raw)]
        if not targets:
            return None
        new = wrap_lines(ctx.content, ctx.path, ctx.settings, only=targets,
                         limits=(soft, hard))
        return new if new != ctx.content else None


# '(' after these words opens a condition or expression, not an argument list.
_NOT_ARGUMENT_LIST = {"if", "for", "while", "switch", "return", "case", "else", "do",
                      "defined", "__attribute__", "__attribute", "__asm__", "asm"}


@register_rule
class UnnecessaryWrap(Rule):
    name = "unnecessary-wrap"
    category = "layout"
    summary = "Arguments split over several lines are joined when they fit on one line."
    explanation = """
        Function arguments and parameters are only wrapped when the line
        would otherwise be too long. A call, prototype or definition whose
        arguments were split over several lines but fit on one line within
        'max' columns (0: settings.max_line_length) is joined:

            Bad:   rc = ble_gattc_write_flat(conn_handle, attr_handle,
                                             value, len, cb, NULL);
            Good:  rc = ble_gattc_write_flat(conn_handle, attr_handle, value, len, cb, NULL);

        Lists are left alone when they contain a comment or a preprocessor
        line, split string literals, or when another wrapped list starts on
        the line of the closing parenthesis. Conditions of if/for/while/
        switch and macro definitions are not affected. If an outer list does
        not fit, wrapped lists inside it are still joined when they fit.
    """
    fixable = True
    options = {"max": 0}  # 0: use settings.max_line_length

    def _candidates(self, ctx: FileContext):
        code = ctx.code_nopp
        lines = ctx.lines
        max_len = int(self.opts["max"]) or int(ctx.settings["max_line_length"])
        found = []
        for m in re.finditer(r"\(", code):
            open_ = m.start()
            ln0, _ = ctx.line_col(open_)
            close = find_matching(code, open_)
            if close is None:
                continue
            ln1, col1 = ctx.line_col(close)
            if ln1 == ln0:
                continue
            # Only argument / parameter lists: '(' after a name or ')'.
            j = open_ - 1
            while j >= 0 and code[j] in " \t":
                j -= 1
            if j < 0:
                continue
            if code[j].isalnum() or code[j] == "_":
                word = re.search(r"(\w+)$", code[:j + 1]).group(1)
                if word in _NOT_ARGUMENT_LIST:
                    continue
            elif code[j] != ")":
                continue
            span = range(ln0, ln1 + 1)
            if any(ln in ctx.comment_lines or ln in ctx.pp_lines for ln in span):
                continue
            parts = [lines[ln - 1].rstrip("\r") for ln in span]
            if any(p.lstrip().startswith('"') for p in parts[1:]):
                continue  # split string literal: kept deliberately
            rest = ctx.code_lines[ln1 - 1][col1 + 1:]
            if rest.count("(") > rest.count(")"):
                continue  # another wrapped list starts here
            joined = parts[0].rstrip()
            for p in parts[1:]:
                p = p.strip()
                if not p:
                    continue
                sep = "" if joined.endswith(("(", "[")) or p.startswith((")", "]", ",", ";")) \
                    else " "
                joined += sep + p
            if len(joined) <= max_len:
                found.append((ln0, ln1, joined))
        # Outermost first; nested lists are handled in a later pass if the
        # outer one is joined, or on their own if it does not fit.
        found.sort(key=lambda f: (f[0], -(f[1] - f[0])))
        keep, last = [], 0
        for f in found:
            if f[0] > last:
                keep.append(f)
                last = f[1]
        return keep

    def check(self, ctx: FileContext):
        return [self.violation(ctx, ln0, 1,
                               f"arguments split over {ln1 - ln0 + 1} lines fit on one line "
                               f"({len(joined)} columns); join them")
                for ln0, ln1, joined in self._candidates(ctx)]

    def fix(self, ctx: FileContext):
        found = self._candidates(ctx)
        if not found:
            return None
        lines = ctx.content.split("\n")
        for ln0, ln1, joined in reversed(found):
            eol = "\r" if lines[ln1 - 1].endswith("\r") else ""
            lines[ln0 - 1:ln1] = [joined + eol]
        return "\n".join(lines)


def _open_parens_per_line(ctx: FileContext):
    """
    For every 1-based line, the offset of the innermost '(' still open at its
    start, or None. Only parentheses count: a line inside '[' or '{' (after
    the last open '(') maps to None. Preprocessor lines are blanked in
    code_nopp, so macros never contribute.
    """
    code = ctx.code_nopp
    stack = []
    out = [None, None]  # index 0 unused, line 1 starts with nothing open
    for i, c in enumerate(code):
        if c in "([{":
            stack.append(i)
        elif c in ")]}":
            if stack:
                stack.pop()
        elif c == "\n":
            top = stack[-1] if stack else None
            out.append(top if top is not None and code[top] == "(" else None)
    return out


# A line after one of these starts a new argument or operand.
_ARGUMENT_BREAKS = (",", "&&", "||", "(")


@register_rule
class ContinuationAlignment(Rule):
    name = "continuation-alignment"
    category = "layout"
    summary = "Wrapped arguments and conditions are aligned with the opening parenthesis."
    explanation = """
        CODING_STANDARDS.md: "When a statement has to be wrapped, break after
        a ',', '&&' or '||' and align the continuation with the opening
        parenthesis."

            Good:  rc = ble_foo(conn_handle, attr_handle,
                                value, len);
            Bad:   rc = ble_foo(conn_handle, attr_handle,
                       value, len);

        If the '(' ends its line, the continuation lines use a hanging
        indent: deeper than the line of the '(' and all at the same column.

            rc = ble_foo(
                conn_handle, attr_handle, value, len);

        Only lines that start a new argument or operand are checked: the
        line above ends with ',', '&&', '||' or the '(' itself. A line that
        continues one expression (after '?', '|', '+', a string literal, ...)
        may be aligned however reads best. Lines starting with ')', lines
        ending with '{' (compound literal arguments), lines inside '[' or
        '{' initializers and macro bodies are not checked either.

        The fix re-indents the line, unless that would exceed
        settings.max_line_length.
    """
    fixable = True

    def _offenders(self, ctx: FileContext):
        """Yield (line, current indent, expected indent, hanging)."""
        opens = _open_parens_per_line(ctx)
        code_lines = ctx.code_nopp.split("\n")
        hanging = {}  # '(' offset -> indent of its first continuation line
        for ln in range(2, len(ctx.lines) + 1):
            o = opens[ln] if ln < len(opens) else None
            if o is None:
                continue
            raw = ctx.lines[ln - 1]
            code = code_lines[ln - 1]
            stripped = code.lstrip(" ")
            if not stripped.strip() or "\t" in raw:
                continue  # blank, comment only, or tabs (no-tabs goes first)
            indent = len(code) - len(stripped)
            o_ln, o_col = ctx.line_col(o)
            if "\t" in ctx.lines[o_ln - 1]:
                continue
            if any(n in ctx.pp_lines for n in range(o_ln, ln)):
                continue  # #if inside the list: parentheses may not balance
            if stripped.startswith(")"):
                continue
            if stripped.rstrip().endswith("{"):
                close = find_matching(ctx.code_nopp, o)
                if close is None or close > ctx.offset(ln) + len(code):
                    continue  # compound literal argument, not a block brace
            prev = next(code_lines[n - 1].rstrip() for n in range(ln - 1, o_ln - 1, -1)
                        if code_lines[n - 1].strip())
            if not prev.endswith(_ARGUMENT_BREAKS):
                continue  # continues an expression, not a new argument
            if prev.lstrip().startswith("}"):
                continue  # follows a compound literal argument, laid out with it
            after = code_lines[o_ln - 1][o_col + 1:]
            if after.strip():
                expected = o_col + 1 + len(after) - len(after.lstrip(" "))
            else:
                if o not in hanging:
                    o_indent = len(code_lines[o_ln - 1]) - len(code_lines[o_ln - 1].lstrip(" "))
                    if indent <= o_indent:
                        yield ln, indent, o_indent + int(ctx.settings["indent_width"]), True
                        continue
                    hanging[o] = indent
                expected = hanging[o]
            if indent != expected:
                yield ln, indent, expected, not after.strip()

    def check(self, ctx: FileContext):
        max_len = int(ctx.settings["max_line_length"])
        out = []
        for ln, indent, expected, hanging in self._offenders(ctx):
            how = "hanging indent" if hanging else "aligned with the opening parenthesis"
            new_len = len(ctx.lines[ln - 1].rstrip("\r")) - indent + expected
            out.append(self.violation(
                ctx, ln, indent + 1,
                f"continuation line indented to column {indent + 1}, "
                f"expected column {expected + 1} ({how})",
                fixable=new_len <= max_len))
        return out

    def fix(self, ctx: FileContext):
        max_len = int(ctx.settings["max_line_length"])
        lines = ctx.content.split("\n")
        changed = False
        for ln, indent, expected, _ in self._offenders(ctx):
            line = lines[ln - 1]
            if len(line.rstrip("\r")) - indent + expected > max_len:
                continue
            lines[ln - 1] = " " * expected + line[indent:]
            changed = True
        return "\n".join(lines) if changed else None

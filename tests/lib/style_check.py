#!/usr/bin/env python3
"""tests/lib/style_check.py: the style rules a script can check (make style).

STYLE-6: a function definition takes at most 4 parameters.
Reads the C files git tracks in core/, sys/, cli/; prints file:line for
each breach and exits 1 when there is one. Python 3.11, standard library.
"""
import re
import subprocess
import sys

# a definition: at column 0, a return type, a tab, the name, the parameter
# list (it may span lines), then a line that is only "{"
DEF = re.compile(r'^[A-Za-z_][^\n;(]*\t\**([A-Za-z_]\w*)\(([^;{]*?)\)\s*\n\{',
                 re.M)


def params(text):
    """the number of parameters in a parameter list's text"""
    text = text.strip()
    if text in ('', 'void'):
        return 0
    depth = 0
    count = 1
    for ch in text:
        if ch == '(':
            depth += 1
        elif ch == ')':
            depth -= 1
        elif ch == ',' and depth == 0:
            count += 1
    return count


def main():
    files = subprocess.run(
        ['git', 'ls-files', 'core/*.c', 'sys/*.c', 'cli/*.c'],
        capture_output=True, text=True, check=True).stdout.split()
    bad = 0
    for path in files:
        text = open(path, encoding='utf-8', errors='replace').read()
        for m in DEF.finditer(text):
            n = params(m.group(2))
            if n > 4:
                line = text.count('\n', 0, m.start()) + 1
                print(f'{path}:{line}: {m.group(1)} takes {n} parameters '
                      '(STYLE-6: at most 4)')
                bad = 1
    print('style: FAIL' if bad else 'style: pass')
    return bad


if __name__ == '__main__':
    sys.exit(main())

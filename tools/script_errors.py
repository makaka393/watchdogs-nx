#!/usr/bin/env python3
"""Watch Dogs (2026-12-30): the game's setjmp / longjmp made real, so a script error ends the script's call and not the game
(app/src/cpu/watchdogs_script_errors.h says why). After every codegen, beside tools/poll_turns.py; idempotent.

Whole lines are replaced, none is added or moved: GCC matches the profile (PGO) by the lines.

  python3 tools/script_errors.py GENERATED_DIR [--check | --undo]
"""
import glob
import os
import re
import sys

LONGJMP = '__imp__sub_83959C00(ctx, base); REX_R1_RELOAD();'
# (the statement's return address, the function, the line after `ctx.lr = ...` as generated, as mended)
CALLS = [
    ('833C8148', 'sub_833C8108', '__imp__sub_83959930(ctx, base); REX_R1_ASSUMED();',
     'RexGuestJump rex_jump(ctx, base); if (setjmp(rex_jump.host)) rex_jump.Back(ctx); else ctx.r3.u64 = 0;'),
    ('833C8C94', 'sub_833C8C58', LONGJMP, 'RexGuestLongjmp(ctx, base); ' + LONGJMP),
    ('83382340', 'sub_833822F0', '__imp__sub_83958E10(ctx, base); REX_R1_ASSUMED();',
     '__imp__sub_83958E10(ctx, base); REX_R1_ASSUMED(); RexScriptError(REX_RAW_ADDR(r1l.u32 + 96));'),
]
# luaL_checktype: the check that a test makes fail
TEST = ('sub_833C5260', 'if (cr6.eq) goto loc_833C5294;', 'if (cr6.eq && !RexScriptErrorDue()) goto loc_833C5294;')
DECLARE = '#include "cpu/watchdogs_script_errors.h"  // tools/script_errors.py'


def edit(text, undo):
    lines = text.split('\n')
    done = []
    for i, line in enumerate(lines):
        for at, name, old, new in CALLS:
            if line.strip() == f'ctx.lr = 0x{at};':
                a, b = ('\t' + new, '\t' + old) if undo else ('\t' + old, '\t' + new)
                if lines[i + 1] not in (a, b):
                    sys.exit(f'{name}: an unknown line after {at}: {lines[i + 1]}')
                lines[i + 1] = b
                done.append(name)
        if line.startswith(f'DEFINE_REX_FUNC({TEST[0]})'):
            a, b = ('\t' + TEST[2], '\t' + TEST[1]) if undo else ('\t' + TEST[1], '\t' + TEST[2])
            k = next((k for k in range(i, i + 80) if lines[k] in (a, b)), None)
            if k is None:
                sys.exit(f'{TEST[0]}: its check is not found')
            lines[k] = b
            done.append(TEST[0])
    if not done:
        return text, done
    have = next((i for i, l in enumerate(lines) if l == DECLARE), None)
    if undo:
        if have is not None:
            lines[have] = ''
    elif have is None:
        start = next(i for i, l in enumerate(lines) if l.startswith('DEFINE_REX_FUNC('))
        blank = next((i for i in range(start - 1, -1, -1) if lines[i].strip() == ''), None)
        if blank is None:
            sys.exit('no empty line for the include')
        lines[blank] = DECLARE
    return '\n'.join(lines), done


def main():
    d = sys.argv[1]
    check, undo = '--check' in sys.argv, '--undo' in sys.argv
    want = {c[1] for c in CALLS} | {TEST[0]}
    marks = re.compile('|'.join(r'DEFINE_REX_FUNC\(%s\)' % n for n in sorted(want)))
    found, changed = set(), 0
    for path in sorted(glob.glob(os.path.join(d, '*_recomp.*.cpp'))):
        text = open(path, encoding='utf-8', newline='').read()
        if not marks.search(text):
            continue
        new, done = edit(text, undo)
        found.update(done)
        assert new.count('\n') == text.count('\n')
        if new != text:
            changed += 1
            if not check:
                open(path, 'w', encoding='utf-8', newline='').write(new)
                print(os.path.basename(path), ', '.join(done))
    if want - found:
        sys.exit('not found: ' + ', '.join(sorted(want - found)))
    print(f'script_errors: {len(found)} functions; {changed} files {"to change" if check else "changed"}')
    sys.exit(1 if check and changed else 0)


if __name__ == '__main__':
    main()

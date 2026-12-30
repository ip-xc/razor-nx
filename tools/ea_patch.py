"""Brings generated code of an older xbe_recomp.exe to the form of the current source (sdk/tools/recomp, EaExpr):
register plus small displacement kept apart, one ARM load instead of two instructions. Correctness does not depend on it.
usage: python -I ea_patch.py <generated/game dir>     (again after every recompile; a second run changes nothing)"""
import glob, os, re, sys

ONE = re.compile(r'^\(uint32_t\)\((ctx\.\w+(?: \+ ctx\.\w+)?(?: \* \d+u)?)( \+ 0x([0-9A-F]+)u)\)$')


def ea(m):
    r, d = m.group(1), int(m.group(3), 16)
    if 'fs_base' in r or not d or 0x10000 <= d < 0xFFFF0000:
        return m.group(0)
    return f'X86_EA((uint32_t)({r}), 0x{d:X}u)'


n = 0
for f in glob.glob(os.path.join(sys.argv[1], 'x86_recomp.*.cpp')):
    s = open(f, encoding='utf-8', newline='').read()
    out = []
    for l in s.split('\n'):
        if l.startswith(('\t{ ', '\tswitch', '\tdefault')):
            m = re.search(r'uint32_t ea = (.*?);', l)
            if m:
                l = l[:m.start()] + 'auto ea = ' + ONE.sub(ea, m.group(1)) + ';' + l[m.end():]
                n += 1
            elif 'x86_icall' in l or l.startswith('\tswitch'):
                l = re.sub(r'X86_MEM32\((\(uint32_t\)\(ctx\.\w+(?: \+ ctx\.\w+)?(?: \* \d+u)?(?: \+ 0x[0-9A-F]+u)\))\)',
                           lambda m: 'X86_MEM32(' + ONE.sub(ea, m.group(1)) + ')', l)
        out.append(l)
    t = '\n'.join(out)
    if t != s:
        open(f, 'w', encoding='utf-8', newline='').write(t)
print(n, 'accesses changed')

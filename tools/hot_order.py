"""Reihenfolge der heissen Funktionen fuer den Linker (--section-ordering-file), aus einem Profil der Switch.
python -I tools/hot_order.py <razor.elf zum Profil> <switch/hot_order.ld> <prof.bin> [<von s> <bis s>]

Der Spielcode ist 31 MB gross, im Rennen laufen davon wenige hundert Funktionen, ueber 1.700 Speicherseiten verstreut.
Beieinander brauchen sie weniger Eintraege in den Adressuebersetzungs- und Befehlspuffern der CPU. Am Code aendert das
nichts. Fehlt ein Name im Programm, wird er uebergangen."""
import bisect
import collections
import struct
import subprocess
import sys

NM = r'C:/msys64/opt/devkitpro/devkitA64/bin/aarch64-none-elf-nm.exe'

elf, out, prof = sys.argv[1:4]
t0, t1 = (float(sys.argv[4]), float(sys.argv[5])) if len(sys.argv) > 5 else (0, 1e9)
addrs, names, sizes = [], [], []
for line in subprocess.run([NM, '-n', '-S', '--defined-only', elf], capture_output=True, text=True, check=True).stdout.splitlines():
    p = line.split()
    if len(p) == 4 and p[2] in 'TtWw':
        addrs.append(int(p[0], 16)); sizes.append(int(p[1], 16)); names.append(p[3])

def find(x):
    i = bisect.bisect_right(addrs, x) - 1
    # mehrere Namen an einer Stelle (sub_X ist ein Zweitname von __imp__sub_X): der erste steht fuer alle
    return bisect.bisect_left(addrs, addrs[i]) if i >= 0 else -1

count = collections.Counter()
data = open(prof, 'rb').read()
for i in range(0, len(data) - 31, 32):
    _, t, pc, lr, *ret = struct.unpack_from('<HHII5I', data, i)
    if not t0 <= t / 100 <= t1:
        continue
    for k, x in enumerate((pc, lr, *ret)):
        if x != 0xFFFFFFFF:
            j = find(x)
            if j >= 0:
                count[j] += 10 if k == 0 else 1  # wo gerechnet wird, zaehlt mehr als wer gerufen hat

done, total = set(), 0
with open(out, 'w', newline='\n') as f:
    f.write('/* tools/hot_order.py, nicht von Hand aendern. .crt0 muss an Adresse 0 bleiben. */\n.text :\n{\n  KEEP (*(.crt0))\n')
    for j, _ in count.most_common():
        same = [names[k] for k in range(j, bisect.bisect_right(addrs, addrs[j]))]
        total += sizes[j]
        for n in same:
            for m in ([n, '__imp__' + n] if n.startswith('sub_') else [n]):
                if m not in done:
                    done.add(m)
                    f.write(f'  *(.text.{m})\n')
    f.write('}\n')
print(len(count), 'Funktionen,', total // 1024, 'KB')

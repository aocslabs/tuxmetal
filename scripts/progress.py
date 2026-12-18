#!/usr/bin/env python3
"""Count the checkboxes in docs/PROGRES.md and redraw the bars there and in README.md."""
import pathlib, re
root = pathlib.Path(__file__).resolve().parent.parent
NAMES = {'mvp': 'Menuju MVP', 'harian': 'Siap dipakai harian'}

def bar(text, key):
    part = re.search(f'<!-- {key} -->(.*?)<!-- /{key} -->', text, re.S)[1]
    marks = re.findall(r'^\s*[-*] \[([ xX])\]', part, re.M)
    done = sum(m != " " for m in marks)
    pct = done * 100 // len(marks)
    return f"**{NAMES[key]}: {pct}%** `{'█' * (pct // 5)}{'░' * (20 - pct // 5)}` {done} dari {len(marks)} langkah"

def redraw(text, source):
    return re.sub(r'(<!-- bar:(\w+) -->).*?(<!-- /bar -->)', lambda m: f'{m[1]}\n{bar(source, m[2])}\n{m[3]}', text, flags=re.S)

demo = '<!-- bar:mvp -->old<!-- /bar --><!-- mvp -->\n- [x] a\n- [X] b\n- [ ] c\n- [ ] d\n<!-- /mvp -->'
assert '50%' in redraw(demo, demo) and '2 dari 4' in redraw(demo, demo) and 'old' not in redraw(demo, demo)

if __name__ == '__main__':
    source = (root / 'docs/PROGRES.md').read_text('utf-8')
    for name in ('docs/PROGRES.md', 'README.md'):
        path = root / name
        path.write_bytes(redraw(path.read_text('utf-8'), source).encode())

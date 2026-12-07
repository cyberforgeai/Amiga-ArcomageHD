"""Translate the pinned upstream card expressions, rejecting unknown syntax."""
import ast
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIELDS = ['tower', 'wall', 'bricks', 'gems', 'recruits', 'brickProd', 'gemProd', 'recruitProd']

def main():
    (ROOT/'tests').mkdir(exist_ok=True)
    source = (ROOT / 'upstream/src/data/cards.ts').read_text(encoding='utf-8')
    blocks = re.split(r'\n  \{\n    // \d+\n', source)[1:]
    assert len(blocks) == 102
    rows, effects = [], []
    for i, block in enumerate(blocks):
        name, desc = [ast.literal_eval(re.search(r'// '+key+r': (.+),', block)[1]) for key in ('name', 'desc')]
        kind, cost, prob = [int(re.search(key+r': (\d+)', block)[1]) for key in ('type', 'cost', 'prob')]
        flags = (1 if 'playagain: true' in block else 0) | (2 if 'drawDiscardPlayagain: true' in block else 0) | (4 if 'undiscardable: true' in block else 0)
        # Explicitly locate the balanced function body, independent of object layout.
        rest = block.split('effect: (p, o) => {', 1)[1]
        depth, end = 1, 0
        for end, char in enumerate(rest):
            depth += (char == '{') - (char == '}')
            if not depth:
                break
        body = rest[:end].strip()
        c = body.replace('===', '==').replace('Math.max', 'maxv').replace('const ', 'int ')
        c = re.sub(r'Math.ceil\(\((.*?)\) / 2\)', r'halfup(\1)', c)
        for field in FIELDS:
            c = c.replace("'"+field+"'", field.upper())
            c = re.sub(r'([po])\.'+field+r'\b', r'\1->v['+field.upper()+']', c)
        c = re.sub(r'\bchange\(', 'chg(', c)
        c = re.sub(r'\bset\(', 'put(', c)
        lines = []
        for line in c.splitlines():
            line = line.strip()
            if line and not line.endswith(('{', '}')):
                line += ';'
            lines.append('        '+line)
        assert not re.search(r'Math\.|=>|\bconst\b|[po]\.', c), c
        effects.append('    case %d: {\n%s\n        break;\n    }' % (i, '\n'.join(lines)))
        rows.append('    {%s, %s, %d, %d, %d, %d}' % (json.dumps(name), json.dumps(desc), kind, cost, prob, flags))
    generated = '/* Generated from ArcoMage HD by Tom Chen (MIT); see LICENSE and THIRD_PARTY.md. */\n'
    generated += '#include "game.h"\nconst Card cards[CARD_COUNT] = {\n'+',\n'.join(rows)+'\n};\n'
    generated += 'void card_effect(int id, Person *p, Person *o) {\n    switch(id) {\n'+'\n'.join(effects)+'\n    }\n}\n'
    (ROOT/'src/cards.c').write_text(generated, encoding='utf-8')
    print('Generated all 102 cards')

if __name__ == '__main__':
    main()

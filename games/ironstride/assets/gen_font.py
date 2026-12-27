#!/usr/bin/env python3
"""The small letters of the instruments and menus: five high, one to five wide. Writes src/font5.h (each letter: its width, then five rows, the left-most dot in bit 4)."""
import os
G = {' ': '../../../../..', '!': 'X/X/X/./X', '"': 'X.X/X.X/.../.../...', '#': '.X.X./XXXXX/.X.X./XXXXX/.X.X.', '$': '.XX/XX./.XX/XX./.X.', '%': 'X..X/..X./.X../X..X/....', '&': '.X../X.X./.X../X.X./.X.X', "'": 'X/X/./././'[:9],
 '(': '.X/X./X./X./.X', ')': 'X./.X/.X/.X/X.', '*': 'X.X/.X./X.X/.../...', '+': '.../.X./XXX/.X./...', ',': '../../../.X/X.', '-': '.../.../XXX/.../...', '.': '././././X', '/': '..X/..X/.X./X../X..',
 '0': '.XX./X..X/X..X/X..X/.XX.', '1': '.X./XX./.X./.X./XXX', '2': 'XXX./...X/.XX./X.../XXXX', '3': 'XXX./...X/.XX./...X/XXX.', '4': 'X..X/X..X/XXXX/...X/...X', '5': 'XXXX/X.../XXX./...X/XXX.', '6': '.XX./X.../XXX./X..X/.XX.', '7': 'XXXX/...X/..X./.X../.X..', '8': '.XX./X..X/.XX./X..X/.XX.', '9': '.XX./X..X/.XXX/...X/.XX.',
 ':': './X/./X/.', ';': '../.X/../.X/X.', '<': '..X/.X./X../.X./..X', '=': '.../XXX/.../XXX/...', '>': 'X../.X./..X/.X./X..', '?': 'XXX./...X/.XX./..../.X..', '@': '.XXX./X.X.X/X.XXX/X..../.XXX.',
 'A': '.XX./X..X/XXXX/X..X/X..X', 'B': 'XXX./X..X/XXX./X..X/XXX.', 'C': '.XXX/X.../X.../X.../.XXX', 'D': 'XXX./X..X/X..X/X..X/XXX.', 'E': 'XXX/X../XX./X../XXX', 'F': 'XXX/X../XX./X../X..', 'G': '.XXX/X.../X.XX/X..X/.XXX', 'H': 'X..X/X..X/XXXX/X..X/X..X', 'I': 'X/X/X/X/X', 'J': '..X/..X/..X/X.X/.X.', 'K': 'X..X/X.X./XX../X.X./X..X', 'L': 'X../X../X../X../XXX',
 'M': 'X...X/XX.XX/X.X.X/X...X/X...X', 'N': 'X..X/XX.X/X.XX/X..X/X..X', 'O': '.XX./X..X/X..X/X..X/.XX.', 'P': 'XXX./X..X/XXX./X.../X...', 'Q': '.XX./X..X/X..X/X.X./.X.X', 'R': 'XXX./X..X/XXX./X.X./X..X', 'S': '.XXX/X.../.XX./...X/XXX.', 'T': 'XXX/.X./.X./.X./.X.', 'U': 'X..X/X..X/X..X/X..X/.XX.', 'V': 'X.X/X.X/X.X/X.X/.X.', 'W': 'X...X/X...X/X.X.X/XX.XX/X...X', 'X': 'X.X/X.X/.X./X.X/X.X', 'Y': 'X.X/X.X/.X./.X./.X.', 'Z': 'XXXX/..X./.X../X.../XXXX',
 '[': 'XX/X./X./X./XX', '\\': 'X../X../.X./..X/..X', ']': 'XX/.X/.X/.X/XX', '^': '.X./X.X/.../.../...', '_': '..../..../..../..../XXXX'}
G["'"] = 'X/X/././.'
o = []
for i in range(64):
    r = G[chr(32 + i)].split('/'); assert len(r) == 5 and len({len(v) for v in r}) == 1, chr(32 + i); o.append('{%d,%s}' % (len(r[0]), ','.join(str(sum(1 << (4 - k) for k, c in enumerate(v) if c == 'X')) for v in r)))
open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../src/font5.h'), 'w').write('/* made by assets/gen_font.py: do not edit */\nstatic const uint8_t FONT5[64][6] = {\n' + ',\n'.join('  ' + ', '.join(o[i:i + 8]) for i in range(0, 64, 8)) + ' };\n')

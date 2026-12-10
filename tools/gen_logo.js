#!/usr/bin/env node
// Writes docs/logo.svg and docs/logo-light.svg, for dark and light pages: the
// owl animated as on the device, plus the wordmark as outlines so it renders
// without the font. Both have a transparent background.
// usage: NODE_PATH=<node_modules with opentype.js> tools/gen_logo.js <dir with pjs700.ttf, pjs800.ttf>
const fs = require('fs');
const path = require('path');
const opentype = require('opentype.js');

const fonts = process.argv[2];
const source = fs.readFileSync(path.join(__dirname, '../src/ui/owl.cpp'), 'utf8');
// The pixel art is read from the firmware so the two cannot drift apart.
const rows = (from, to) => source.slice(source.indexOf(from), source.indexOf(to)).match(/"[.BWDAK]{16}"/g).map(r => r.slice(1, -1));
const OWL = rows('OWL[19]', 'EYES[3][3]');
const eyeRows = rows('EYES[3][3]', 'constexpr int W');
const EYES = [0, 1, 2].map(i => eyeRows.slice(i * 3, i * 3 + 3));
if (OWL.length !== 19 || eyeRows.length !== 9) throw new Error('could not read the owl from owl.cpp');

// The Night and Light themes. As on the device, light adds an outline (O).
const VARIANTS = {
  'logo.svg': { B: '#D8C3AD', W: '#F8FAFC', D: '#2D3748', A: '#F59E0B', K: '#0D1117', text: '#F8FAFC' },
  'logo-light.svg': { B: '#5C4E3C', W: '#FFFFFF', D: '#10141A', A: '#B86E00', K: '#10141A', O: '#10141A', text: '#10141A' },
};
let COLOR;
const SCALE = 8, LEFT = 32, TOP = 24, TICK = 0.15;

// Empty cells touching a filled one become 'O', one cell of margin all around.
function outline(grid) {
  const cells = [-1, ...grid.keys(), grid.length].map(y => ['.', ...(grid[y] || '.'.repeat(16)), '.']);
  const filled = (x, y) => cells[y]?.[x] !== undefined && !'.O'.includes(cells[y][x]);
  cells.forEach((row, y) => row.forEach((c, x) => {
    if (c === '.' && (filled(x - 1, y) || filled(x + 1, y) || filled(x, y - 1) || filled(x, y + 1))) row[x] = 'O';
  }));
  return cells.map(row => row.join(''));
}

function rects(grid, y0) {
  let out = '';
  // The outline reaches one cell beyond the art on every side.
  const shift = COLOR.O ? 0 : 1;
  if (COLOR.O) grid = outline(grid);
  grid.forEach((row, y) => {
    for (let x = 0; x < row.length;) {
      let w = 1;
      while (row[x + w] === row[x]) w++;
      if (row[x] !== '.') out += `<rect x="${LEFT + (x + shift) * SCALE}" y="${TOP + (y0 + y + shift) * SCALE}" width="${w * SCALE}" height="${SCALE}" fill="${COLOR[row[x]]}"/>`;
      x += w;
    }
  });
  return out;
}

// A group visible only during the ticks where `on` is true, looping.
function frame(content, ticks, on) {
  const values = [], times = [];
  for (let t = 0; t < ticks; t++) {
    const v = on(t) ? 1 : 0;
    if (v !== values[values.length - 1]) { values.push(v); times.push(+(t / ticks).toFixed(5)); }
  }
  return `<g opacity="${values[0]}"><animate attributeName="opacity" calcMode="discrete" values="${values.join(';')}" keyTimes="${times.join(';')}" dur="${+(ticks * TICK).toFixed(2)}s" repeatCount="indefinite"/>${content}</g>`;
}

const body = OWL.slice(0, 16).map((r, y) => (y >= 5 && y <= 7 ? '.'.repeat(16) : r));
const eyeAt = t => (t < 2 || t === 22 ? 1 : t >= 10 && t < 18 ? 2 : 0);

function perch(offset) {
  const m = [0, 1, 2].map(() => Array(16).fill('.'));
  m[2].fill('A');
  for (const x of [6, 9]) m[0][x] = m[1][x] = 'A';
  const wrap = x => ((x % 16) + 16) % 16;
  for (let d = 0; d < 3; d++) m[2][wrap(offset + d)] = '.';
  m[1][wrap(offset)] = m[1][wrap(offset + 2)] = m[0][wrap(offset + 1)] = 'A';
  return m.map(r => r.join(''));
}
function text(weight, string, x, y, size, color, tracking = 0) {
  const font = opentype.loadSync(path.join(fonts, `pjs${weight}.ttf`));
  let out = '';
  for (const glyph of font.stringToGlyphs(string)) {
    out += glyph.getPath(x, y, size).toPathData(2);
    x += glyph.advanceWidth * size / font.unitsPerEm + tracking * size;
  }
  return `<path fill="${color}" d="${out}"/>`;
}

for (const [name, colors] of Object.entries(VARIANTS)) {
  COLOR = colors;
  const eyes = EYES.map((grid, i) => frame(rects(grid, 5), 40, t => eyeAt(t) === i)).join('');
  const spikes = Array.from({ length: 16 }, (_, f) => frame(rects(perch((12 + f) % 16), 16), 16, t => t === f)).join('');
  // Perch first, so that its outline never covers the owl.
  const svg = `<svg xmlns="http://www.w3.org/2000/svg" width="520" height="216" viewBox="0 0 520 216" role="img" aria-label="Bura Monitor">
<g shape-rendering="crispEdges">${spikes}${rects(body, 0)}${eyes}</g>
${text(800, 'bura', 214, 124, 96, colors.text, -0.03)}
${text(700, 'stocks · news · weather', 218, 162, 21, colors.A)}
</svg>
`;
  fs.writeFileSync(path.join(__dirname, '../docs', name), svg);
  console.log('docs/' + name, svg.length, 'bytes');
}

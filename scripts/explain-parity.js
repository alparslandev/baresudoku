'use strict';
const fs = require('fs');
const path = require('path');
const vm = require('vm');

const web = path.resolve(process.argv[2]);
const file = process.argv[3];
const off = (process.argv[4] || '').split(',').filter(Boolean).map(Number);
const langs = (process.argv[5] || 'en,tr').split(',');
const count = +process.argv[6] || 40;

const src = name => fs.readFileSync(path.join(web, 'src', name), 'utf8');
const texts = JSON.parse(fs.readFileSync(path.join(web, 'i18n', 'explain.json'), 'utf8')).languages;
const context = vm.createContext({ Math });
vm.runInContext(src('engine.js') + '\n' + src('explain.js') + '\nthis.Sudoku = Sudoku; this.createExplainer = createExplainer; this.bit = bit;', context);
const { Sudoku, createExplainer, bit } = context;

const HARDEST = [
  '100007090030020008009600500005300900010080002600004000300000010040000007007000300',
  '100000002090400050006000700050903000000070000000850040700000600030009080002000001',
  '000000039000001005003050800008090006070002000100400000009080050020000600400700000',
  '000000012000000003002300400001800005060070800000009000008500000900040500470006000',
  '800000000003600000070090200050007000000045700000100030001000068008500010090000400'
];

function states() {
  if (fs.existsSync(file)) return fs.readFileSync(file, 'utf8').trim().split('\n');
  const list = [];
  const examples = JSON.parse(src('examples.json'));
  for (const tech of Object.keys(examples)) for (const ex of examples[tech]) list.push(ex.values + ' ' + ex.given);
  const gen = new Sudoku();
  const puzzles = HARDEST.slice();
  for (let i = 0; i < count; i++) {
    gen.seed(7100 + i);
    puzzles.push(gen.generate(2 + i % 3).join(''));
  }
  const walker = new Sudoku();
  for (const line of puzzles) {
    const given = Array.from(line, ch => ch.charCodeAt(0) - 48);
    walker.load(given);
    let n = 0;
    while (!walker.complete() && !walker.stuck() && n < 400) {
      const values = Array.from(walker.lv).join('');
      const t = walker.step();
      if (t < 0) break;
      if (t === 0 && n % 3 === 0) list.push(values + ' ' + line);
      if (t === 0) n++;
    }
  }
  fs.writeFileSync(file, list.join('\n') + '\n');
  return list;
}

function explainHint(engine, explainer, values, givens) {
  engine.tracing = true;
  engine.load(values);
  const removedAt = new Uint16Array(729);
  const sections = [];
  let steps = 0, single = false;
  while (!engine.complete() && !engine.stuck()) {
    const before = Array.from(engine.lc);
    const t = engine.step();
    if (t < 0) break;
    if (t === 0) {
      single = values[engine.stepCell] === 0;
      break;
    }
    const elim = [], masks = new Array(81).fill(0);
    for (let c = 0; c < 81; c++) {
      if (engine.lv[c]) continue;
      masks[c] = before[c] & ~engine.lc[c];
      for (let d = 1; d <= 9; d++) if (masks[c] & bit(d)) elim.push([c, d]);
    }
    steps++;
    const out = explainer.explain({ t, engine, unit: engine.stepUnit, cell: -1, d: 0, values, cands: before, elim, removedAt, rating: engine.stepRating });
    if (!out) {
      engine.tracing = false;
      return null;
    }
    for (const [c, d] of elim) if (!removedAt[c * 9 + d - 1]) removedAt[c * 9 + d - 1] = steps;
    sections.push({ tech: t, unit: -1, cell: -1, digit: 0, out, cands: before, elim: masks });
  }
  engine.tracing = false;
  if (!single || !engine.hint(values, givens)) return null;
  const cands = Array.from(engine.hintBefore);
  const out = explainer.explain({ t: 0, engine, unit: engine.stepUnit, cell: engine.stepCell, d: engine.stepDigit, values, cands, elim: [], removedAt, rating: 0 });
  if (!out) return null;
  sections.push({ tech: 0, unit: engine.stepUnit, cell: engine.stepCell, digit: engine.stepDigit, out, cands, elim: Array.from(engine.hintCross) });
  return sections;
}

const list = states();
const out = [];
for (const lang of langs) {
  const explainer = createExplainer(texts[lang] || texts.en, lang);
  const engine = new Sudoku();
  for (const id of off) engine.techOff[id] = 1;
  list.forEach((line, index) => {
    const [v, g] = line.split(' ');
    const values = Array.from(v, ch => ch.charCodeAt(0) - 48);
    const givens = Array.from(g, ch => ch.charCodeAt(0) - 48);
    const sections = explainHint(engine, explainer, values, givens);
    out.push('P ' + lang + ' ' + index + ' ' + (sections ? sections.length : 0));
    for (const s of sections || []) {
      out.push('S ' + s.tech + ' ' + s.unit + ' ' + s.cell + ' ' + s.digit);
      for (const l of s.out.lines) out.push('L ' + l);
      const key = [], area = [], elim = [];
      for (let c = 0; c < 81; c++) {
        if (s.out.marks.key.has(c)) key.push(c);
        if (s.out.marks.unit.has(c)) area.push(c);
        if (s.elim[c]) elim.push(c + ':' + s.elim[c]);
      }
      out.push('K ' + key.join(','));
      out.push('U ' + area.join(','));
      out.push('E ' + elim.join(','));
      out.push('C ' + s.cands.join(','));
    }
  });
}
process.stdout.write(out.join('\n') + '\n');

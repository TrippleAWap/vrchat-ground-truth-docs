// Reads the C++ headers in docs/formats with clang's JSON AST plus the source comments.
// Exports parseHeader(file) -> {top, decls, lines}; every decl carries its source line and the
// comments beside it. No npm dependencies.
import {execFileSync} from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';

export const CLANGXX = process.env.CLANGXX || 'clang++';

// Byte offset -> 1-based line, for one file.
function lineIndex(buf) {
  const starts = [0];
  for (let i = 0; i < buf.length; i++) if (buf[i] === 10) starts.push(i + 1);
  return off => {
    let lo = 0, hi = starts.length - 1;
    while (lo < hi) { const mid = (lo + hi + 1) >> 1; if (starts[mid] <= off) lo = mid; else hi = mid - 1; }
    return lo + 1;
  };
}

// Position of the `//` that starts a comment on a line, outside string and char literals.
export function commentCol(s) {
  let q = null;
  for (let i = 0; i < s.length - 1; i++) {
    const c = s[i];
    if (q) { if (c === '\\') i++; else if (c === q) q = null; continue; }
    if (c === '"' || c === "'") { q = c; continue; }
    if (c === '/' && s[i + 1] === '/') return i;
  }
  return -1;
}
const isCommentLine = s => /^\s*\/\//.test(s);
const commentText = s => s.slice(commentCol(s) + 2).replace(/^ /, '').trimEnd();

// Top block: `// Key:  text` lines (with continuation lines) before `#pragma once`.
function topBlock(lines) {
  const top = {}, order = [];
  let key = null;
  for (const raw of lines) {
    if (!isCommentLine(raw)) break;
    const t = raw.replace(/^\/\/ ?/, '');
    const m = /^([A-Z][A-Za-z]*):\s+(.*)$/.exec(t);
    if (m && !/^\s/.test(t)) { key = m[1]; top[key] = [m[2].trimEnd()]; order.push(key); }
    else if (!t.trim()) { key = 'About'; if (!top.About) { top.About = []; order.push('About'); } else top.About.push(''); }
    else if (key) top[key].push(t.trimEnd());
  }
  return {top, order};
}

// Comment lines directly above line `ln` (1-based), stopping at a blank or code line, and skipping
// `// ----` / `// ====` rules.
export function leadingComment(lines, ln) {
  const out = [];
  for (let i = ln - 2; i >= 0; i--) {
    const s = lines[i];
    if (!isCommentLine(s)) break;
    const t = commentText(s);
    if (/^[-=]{10,}$/.test(t.trim())) break;
    out.unshift(t);
  }
  return out;
}

// Comment lines directly above a member or enumerator on line `ln`, at the member's own
// indentation or left of it (deeper lines continue the previous member's comment).
export function aboveComment(lines, ln) {
  const s = lines[ln - 1] ?? '';
  const indent = s.length - s.trimStart().length;
  const out = [];
  for (let i = ln - 2; i >= 0; i--) {
    const n = lines[i];
    if (!isCommentLine(n) || commentCol(n) > indent) break;
    const t = commentText(n);
    if (/^[-=]{10,}$/.test(t.trim())) break;
    out.unshift(t);
  }
  return out;
}

// Trailing comment of the code on line `ln`, plus continuation lines: comment-only lines below it
// whose `//` sits at (or right of) the trailing comment's column.
export function trailingComment(lines, ln) {
  const s = lines[ln - 1] ?? '';
  const col = commentCol(s);
  const indent = s.length - s.trimStart().length;
  const out = col >= 0 && s.slice(0, col).trim() ? [s.slice(col + 2).replace(/^ /, '').trimEnd()] : [];
  // continuation: comment-only lines indented deeper than the code they belong to
  for (let i = ln; i < lines.length; i++) {
    const n = lines[i];
    if (!isCommentLine(n)) break;
    const c = commentCol(n);
    if (c <= indent) break;
    out.push(n.slice(c + 2).trim());
  }
  return out;
}

function runClang(file, ns, incDir) {
  const out = execFileSync(CLANGXX, ['-std=c++20', '-fsyntax-only', '-Xclang', '-ast-dump=json',
    '-Xclang', '-ast-dump-filter=' + ns, '-I', incDir, file], {maxBuffer: 1 << 30, stdio: ['ignore', 'pipe', 'pipe']});
  // The filter prints every matching decl; the first is the namespace itself.
  const s = out.toString('utf8');
  let depth = 0, end = -1, q = false;
  for (let i = 0; i < s.length; i++) {
    const c = s[i];
    if (q) { if (c === '\\') i++; else if (c === '"') q = false; continue; }
    if (c === '"') q = true; else if (c === '{') depth++; else if (c === '}') { depth--; if (!depth) { end = i + 1; break; } }
  }
  return JSON.parse(s.slice(s.indexOf('{'), end));
}

const typeOf = t => t ? (t.qualType || '') : '';

// Parse one header. Returns {file, ns, top, order, lines, decls}; decls are in source order:
//   {kind:'enum', name, line, base, values:[{n, v, line, c:[...]}], lead:[...], tail:[...]}
//   {kind:'record', name, tag, line, end, packed, fields:[{n, type, desugared, line, c:[...]}], lead, tail, tparams}
//   {kind:'var', name, line, end, type, text}
//   {kind:'ns', name, line, end, comment, text}
export function parseHeader(file, ns) {
  const buf = fs.readFileSync(file);
  const text = buf.toString('utf8');
  const lines = text.split('\n');
  const toLine = lineIndex(buf);
  const ast = runClang(file, ns, path.dirname(file));
  const base = path.basename(file);
  const decls = [];
  const lineOf = n => toLine(n.loc.offset ?? n.loc.expansionLoc?.offset);
  const endOf = n => toLine(n.range.end.offset ?? n.range.end.expansionLoc?.offset);
  const fromThisFile = n => {
    // clang prints `file` only when it changes; the namespace filter keeps us inside `file`
    // except for decls from included headers, which live in other namespaces anyway.
    return n.loc && (n.loc.offset != null || n.loc.expansionLoc);
  };
  const record = (r, tparams) => {
    const line = lineOf(r);
    const fields = [];
    for (const f of r.inner || []) {
      if (f.kind !== 'FieldDecl') continue;
      const fl = lineOf(f);
      fields.push({n: f.name, type: typeOf(f.type), desugared: f.type.desugaredQualType || f.type.qualType, line: fl, c: trailingComment(lines, fl), above: aboveComment(lines, fl)});
    }
    return {kind: 'record', name: r.name, tag: r.tagUsed, line, end: endOf(r), packed: (r.inner || []).some(x => x.kind === 'MaxFieldAlignmentAttr'),
      fields, lead: leadingComment(lines, toLine(r.range.begin.offset)), tail: trailingComment(lines, line), tparams};
  };
  const walk = (node, inNs) => {
    for (const d of node.inner || []) {
      if (!fromThisFile(d) || d.isImplicit) continue;
      if (d.kind === 'EnumDecl') {
        const line = lineOf(d);
        const values = (d.inner || []).filter(x => x.kind === 'EnumConstantDecl').map(x => {
          const ce = (x.inner || []).find(y => y.kind === 'ConstantExpr');
          const vl = lineOf(x);
          return {n: x.name, v: ce ? BigInt(ce.value) : null, line: vl, c: trailingComment(lines, vl), above: aboveComment(lines, vl)};
        });
        // implicit values: previous + 1
        let prev = -1n;
        for (const v of values) { if (v.v == null) v.v = prev + 1n; prev = v.v; }
        decls.push({kind: 'enum', name: d.name, line, end: endOf(d), base: typeOf(d.fixedUnderlyingType), values,
          lead: leadingComment(lines, toLine(d.range.begin.offset)), tail: trailingComment(lines, line), inNs});
      } else if (d.kind === 'CXXRecordDecl' && d.completeDefinition && d.name) {
        decls.push({...record(d), inNs});
      } else if (d.kind === 'ClassTemplateDecl') {
        const r = (d.inner || []).find(x => x.kind === 'CXXRecordDecl');
        const tparams = (d.inner || []).filter(x => x.kind === 'TemplateTypeParmDecl').map(x => x.name);
        if (r && r.completeDefinition) decls.push({...record(r, tparams), line: lineOf(r), lead: leadingComment(lines, toLine(d.range.begin.offset)), inNs});
      } else if (d.kind === 'VarDecl') {
        const line = lineOf(d), end = endOf(d);
        decls.push({kind: 'var', name: d.name, line, end, type: typeOf(d.type), text: lines.slice(line - 1, end).join('\n'),
          lead: leadingComment(lines, toLine(d.range.begin.offset)), inNs});
      } else if (d.kind === 'NamespaceDecl') {
        const line = lineOf(d), end = endOf(d);
        const s = lines[line - 1];
        decls.push({kind: 'ns', name: d.name, line, end, comment: commentCol(s) >= 0 ? commentText(s) : '',
          text: lines.slice(line, end - 1).join('\n'), lead: leadingComment(lines, line)});
        walk(d, d.name);
      }
    }
  };
  walk(ast, null);
  decls.sort((a, b) => a.line - b.line);
  const {top, order} = topBlock(lines);
  return {file: base, ns, top, order, lines, decls};
}

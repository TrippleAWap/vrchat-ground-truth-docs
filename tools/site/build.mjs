#!/usr/bin/env node
// Builds web/index.html, the reference site, from the C++ headers in docs/formats.
//
//   node tools/site/build.mjs            (run python tools/gen_api.py first: it writes build/site/http-pages.js)
//
// Reads every header with clang's JSON AST (CLANGXX, default clang++) plus the comments beside
// each declaration, maps it onto the data model of the re-format-docs site template
// (tools/site/template.html), merges the generated REST pages and writes one self-contained,
// deterministic HTML file. No npm dependencies.
import fs from 'node:fs';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
import {parseHeader, leadingComment} from './headers.mjs';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..', '..');
const FORMATS = path.join(ROOT, 'docs', 'formats');
const TEMPLATE = path.join(ROOT, 'tools', 'site', 'template.html');
const HTTP_JS = path.join(ROOT, 'build', 'site', 'http-pages.js');
const OUT = path.join(ROOT, 'web', 'index.html');
const REPO = 'https://github.com/TrippleAWap/vrchat-ground-truth-docs/blob/main/docs/formats/';

// One sidebar group per header, in stack order. `anchor` is the entry that carries the header's
// top comment (Format, Covers, Order, Notes, TODO, ...) and opens the group.
const HEADERS = [
  {file: 'photon-transport.hpp', ns: 'photon_transport', group: 'photon-transport', title: 'Photon transport', anchor: 'PhotonPacketHeader'},
  {file: 'photon-serialization.hpp', ns: 'photon_ser', group: 'photon-serialization', title: 'Photon serialization', anchor: 'P18TypedValue'},
  {file: 'photon-messages.hpp', ns: 'photon_msg', group: 'photon-messages', title: 'Photon messages', anchor: 'PhotonEnvelope'},
  {file: 'vrchat-events.hpp', ns: 'vrc_events', group: 'vrchat-events', title: 'VRChat events', anchor: 'VrcEventCode'},
  {file: 'vrchat-movement.hpp', ns: 'vrc_movement', group: 'vrchat-movement', title: 'VRChat movement', anchor: 'VrcMovePayload'},
  {file: 'vrchat-flatbuffers.hpp', ns: 'vrc_fb', group: 'vrchat-flatbuffers', title: 'VRChat FlatBuffers', anchor: 'Fb8SerializedObjects'},
  {file: 'vrchat-eac.hpp', ns: 'vrc_eac', group: 'vrchat-eac', title: 'EasyAntiCheat relay', anchor: 'eac-session'},
  {file: 'vrchat-eac-module.hpp', ns: 'vrc_eac_module', group: 'eac-module', title: 'EasyAntiCheat module', anchor: 'EacContainerHeader'},
  {file: 'vrchat-join.hpp', ns: 'vrc_join', group: 'vrchat-join', title: 'Join sequence', anchor: 'join'},
  {file: 'vrchat-auth.hpp', ns: 'vrc_auth', group: 'vrchat-auth', title: 'Auth & attestation', anchor: 'auth-login'},
  {file: 'vrchat-osc.hpp', ns: 'vrc_osc', group: 'vrchat-osc', title: 'OSC', anchor: 'OscMessage'},
  {file: 'vrchat-pipeline.hpp', ns: 'vrc_pipeline', group: 'vrchat-pipeline', title: 'Pipeline WebSocket', anchor: 'pipeline'},
  {file: 'unity-assetbundle.hpp', ns: 'unityfs', group: 'unity', title: 'Unity AssetBundle', anchor: 'BundleHeader'},
];
// State machines: transition table -> page key and title.
const MACHINES = {
  kPhotonConnectionTransitions: {key: 'photon-connection', title: 'Photon peer connection'},
  kDatagramCipherTransitions: {key: 'datagram-cipher', title: 'Datagram encryption latch'},
  kJoinTransitions: {key: 'join', title: 'Join: launch to in room'},
  kAuthTransitions: {key: 'auth-login', title: 'Login & attestation: launch to join'},
  kEacSessionTransitions: {key: 'eac-session', title: 'EOS AntiCheat session'},
};

// ------------------------------------------------------------------------------------------
// Small helpers
// ------------------------------------------------------------------------------------------
const esc = s => String(s).replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
const PRIM = {
  'std::uint8_t': 'u8', 'std::int8_t': 'i8', 'std::uint16_t': 'u16', 'std::int16_t': 'i16', 'std::uint32_t': 'u32',
  'std::int32_t': 'i32', 'std::uint64_t': 'u64', 'std::int64_t': 'i64', 'float': 'f32', 'double': 'f64', 'char': 'char',
  'char16_t': 'char16', 'unsigned char': 'u8', 'signed char': 'i8', 'bool': 'bool',
};
const ZS = {u8: 1, i8: 1, u16: 2, i16: 2, u32: 4, i32: 4, u64: 8, i64: 8, f32: 4, f64: 8, char: 1, char16: 2, bool: 1};
const P = t => ({k: 'p', t});
const RAW = () => ({k: 'vec', of: 'u8', count: 'eos'});
const unqual = s => s.replace(/^(const\s+)?/, '').replace(/\b\w+::(?=[A-Za-z_])/g, '').trim();
const clause = s => s.split(/;|\.\s/)[0];
const dateRe = /^(\d{4}-\d{2}-\d{2})\s+(.*)$/;

function splitTemplateArgs(s) {           // "A, std::pair<B, C>" -> ["A", "std::pair<B, C>"]
  const out = []; let d = 0, cur = '';
  for (const c of s) {
    if (c === '<') d++; else if (c === '>') d--;
    if (c === ',' && !d) { out.push(cur.trim()); cur = ''; } else cur += c;
  }
  if (cur.trim()) out.push(cur.trim());
  return out;
}
// C++ type string -> {kind, ...}
function cppType(q) {
  q = q.replace(/^const\s+/, '').trim();
  let m;
  if ((m = /^(.*?)\s*\[(\w+)\]$/.exec(q))) return {kind: 'carr', of: cppType(m[1]), len: Number(m[2])};
  if ((m = /^std::(vector|optional|variant|array|pair)<(.*)>$/.exec(q))) {
    const args = splitTemplateArgs(m[2]);
    if (m[1] === 'array') return {kind: 'carr', of: cppType(args[0]), len: Number(args[1])};
    return {kind: m[1], args: args.map(cppType), text: q};
  }
  if (q === 'std::string' || q === 'std::string_view' || q === 'const char *') return {kind: 'string', text: q};
  if (PRIM[q]) return {kind: 'prim', t: PRIM[q], text: q};
  return {kind: 'named', name: unqual(q), text: q};
}

// ------------------------------------------------------------------------------------------
// Read every header
// ------------------------------------------------------------------------------------------
const H = HEADERS.map(h => ({...h, ...parseHeader(path.join(FORMATS, h.file), h.ns)}));
const enumsByName = {}, recordsByName = {};
for (const h of H) for (const d of h.decls) {
  if (d.kind === 'enum') enumsByName[d.name] = {...d, h};
  if (d.kind === 'record') recordsByName[d.name] = {...d, h};
}
const TYPES = {}, PAGES = {}, ENTRY_LINES = [];   // ENTRY_LINES: [file, line, key] for note placement
const consumed = new Set();                        // records shown inside a page instead of TYPES

// Transition element structs belong to their machine page.
for (const h of H) for (const d of h.decls) if (d.kind === 'var' && MACHINES[d.name]) {
  const m = /std::array<(\w+),/.exec(d.type); if (m) consumed.add(m[1]);
}
// Every pipeline struct is a JSON shape on the pipeline channel page.
for (const d of H.find(h => h.ns === 'vrc_pipeline').decls) if (d.kind === 'record') consumed.add(d.name);

// ------------------------------------------------------------------------------------------
// Text -> HTML
// ------------------------------------------------------------------------------------------
let LINKABLE = new Set();
function linkify(text) {
  return esc(text).replace(/\b(?:[a-z_]+::)?([A-Z][A-Za-z0-9_]*)\b/g, (all, n, off, s) => {
    if (!LINKABLE.has(n)) return all;
    const before = s.slice(Math.max(0, off - 6), off);
    if (/[\w/.#]$/.test(before) || /&\w*$/.test(before)) return all;
    return `<a href="#/${n}">${esc(all)}</a>`;
  });
}
const statusOf = text => /\bTODO\b/.test(text) ? 'todo' : /\[uncertain\]/.test(text) ? 'unc' : null;
const joinLines = L => L.map(s => s.trim()).filter(Boolean).join(' ').replace(/\s+/g, ' ');
// short code comment: cut at a word boundary, no trailing space
const clip = (s, n) => { s = String(s || '').trim(); return s.length <= n ? s : s.slice(0, n).replace(/\s+\S*$/, '').trimEnd() + '…'; };

// Source references in a comment line: "docs/protocol/x.md §2.3", "x.md:147", "captures/..."
const SRC_RE = /(?:docs\/protocol\/)?(?:captures\/)?[\w.-]+\.(?:md|txt|hex|go|cs|js|yaml|unity|prefab)(?::\d+)?(?:\s+§[\d.]+(?:[-,]\s*§?[\d.]+)*)?/g;
const DOC_REF = /(?:docs\/protocol\/|captures\/)[\w./-]+(?::\d+)?(?:\s+(?:§[\d.]+(?:-§?[\d.]+)?|\([^)]*\))(?:,?\s*(?:§[\d.]+(?:-§?[\d.]+)?|"[^"]+"))*)?/g;
function splitLead(lines) {
  // Leading comment of a declaration -> {lead lines, sources [[ref, what]]}
  const lead = [], src = [];
  for (const raw0 of lines) {
    let raw = raw0;
    DOC_REF.lastIndex = 0;
    if (/\S/.test(raw) && !/^\s*docs\//.test(raw) && DOC_REF.test(raw)) {
      DOC_REF.lastIndex = 0;
      for (const m of raw.match(DOC_REF)) src.push([m.replace(/[;,.]$/, ''), '']);
      raw = raw.replace(DOC_REF, '').replace(/\s*;\s*(?=;|$)/g, '').replace(/^[;,\s]+|[;,\s]+$/g, '').replace(/\s{2,}/g, ' ');
      if (raw && !/[.:!?)]$/.test(raw)) raw += '.';
    }
    DOC_REF.lastIndex = 0;
    const s = raw.trim();
    if (!s) continue;
    if (/^https?:\/\/\S+$/.test(s)) { src.push([s, '']); continue; }
    const parts = s.split(/;\s+/);
    if (parts.every(p => /^(docs\/|captures\/|[\w.-]+\.md\b|retail client capture|retail capture|rev |client (enum|struct|table|union)s? )/.test(p))) {
      for (const p of parts) src.push([p.replace(/[;,.]$/, ''), '']);
      if (lead.length) lead[lead.length - 1] = lead[lead.length - 1].replace(/\s*[;,]\s*$/, '.');   // the sentence ended at the refs
      continue;
    }
    const keep = [];
    for (const p of parts) {
      if (/^docs\/\S+/.test(p)) src.push([p.replace(/[;,.]$/, ''), '']); else keep.push(p);
    }
    let k = keep.join('; ');
    if (keep.length < parts.length && k && !/[.:!?)]$/.test(k)) k += '.';
    lead.push(k);
  }
  return {lead, src};
}
function refsIn(text) { return [...new Set(text.match(SRC_RE) || [])]; }

// Header history: [[date, text]] entries.
function historyOf(h) {
  const out = []; let cur = null;
  for (const l of h.top.History || []) {
    const m = dateRe.exec(l.trim());
    if (m) { cur = [m[1], m[2]]; out.push(cur); } else if (cur && l.trim()) cur[1] += ' ' + l.trim();
  }
  return out.map(([d, t]) => [d, t.replace(/\s+/g, ' ').trim()]);
}
function historyFor(h, name) {
  const all = historyOf(h);
  const mine = all.filter(([, t]) => new RegExp(`\\b${name}\\b`).test(t));
  const base = all[all.length - 1];
  if (base && !mine.includes(base)) mine.push(base);
  return mine.map(([d, t]) => [d, t.length > 200 ? t.slice(0, 197) + '…' : t]);
}
const topSources = h => joinLines(h.top.Sources || []).split(/;\s+|,\s+(?=docs\/)/).filter(Boolean).slice(0, 4).map(s => [s, 'header Sources']);

// ------------------------------------------------------------------------------------------
// Enums
// ------------------------------------------------------------------------------------------
const flagsEnum = e => /\bBit mask\b/i.test(e.lead.join(' '));
const baseOf = q => PRIM[q] || null;
function enumEntry(e, h) {
  const base = baseOf(e.base);
  const isFlags = flagsEnum(e);
  const gaps = [];
  let values = e.values.map(v => {
    if (v.above.length) gaps.push([`Before ${v.n}`, linkify(joinLines(v.above))]);
    const text = joinLines(v.c).replace(/^0x[0-9A-Fa-f]+\.?\s*/, '');
    const o = {n: v.n, v: v.v > 9007199254740991n || v.v < -9007199254740991n ? v.v : Number(v.v), d: linkify(text)};
    const st = statusOf(text); if (st) o.st = st;
    return o;
  });
  const extra = [];
  if (isFlags) {
    const zero = values.filter(v => Number(v.v) === 0);
    values = values.filter(v => Number(v.v) !== 0);
    for (const z of zero) extra.push(`<code>${z.n}</code> = 0 means no bits set${z.d ? ' (' + z.d + ')' : ''}.`);
  }
  const {lead, src} = splitLead(e.lead);
  const conf = values.filter(v => !v.st).length;
  return {
    kind: isFlags ? 'flags' : 'enum', group: h.group, file: h.file, line: e.line, base: base === 'bool' ? 'u8' : base,
    lead: [linkify(joinLines(lead)) || `Enum in <code>${h.file}</code>.`, ...extra].join(' '),
    facts: [['Storage', base], ['Values', String(values.length)], ['Uncertain or TODO', `${values.length - conf} of ${values.length}`], ['Header', `${h.file}:${e.line}`]],
    values, notes: gaps, sources: src.length ? src : topSources(h), refs: [], history: historyFor(h, e.name),
  };
}

// ------------------------------------------------------------------------------------------
// Structs
// ------------------------------------------------------------------------------------------
const KEYED = /^(param \d|key \d|key "|keys? \d|\[\d+\]|"[^"]+"|query |\d+\s+\S|'.'|Sec-|header |Host:|Content-Length|appends )/;
const MODEL_SECTION = /models?, not byte overlays|TypeTree models|no byte layout|not a byte layout/i;
const isFixedT = c => c.kind === 'prim' || (c.kind === 'carr' && isFixedT(c.of)) ||
  (c.kind === 'named' && (enumsByName[c.name] || (recordsByName[c.name] && recordsByName[c.name].packed)));
const memberText = f => joinLines(f.c);
const stripOffset = s => s.replace(/^0x[0-9A-Fa-f]+\s*/, '').replace(/^bit \d+\s+/, '');

function classify(r, section) {
  if (r.tag === 'union') return 'union';
  const lead = r.lead.join(' ');
  if (MODEL_SECTION.test(lead) || MODEL_SECTION.test(section)) return 'model';
  const texts = r.fields.map(memberText);
  const keyed = texts.filter(t => KEYED.test(t)).length;
  const offsets = texts.filter(t => /^0x[0-9A-Fa-f]+\b/.test(t)).length;
  if (keyed && keyed * 2 >= r.fields.length && !offsets) return 'model';
  if (r.packed && r.fields.every(f => isFixedT(cppType(f.type)))) return 'fixed';
  if (r.packed || offsets || /variable size/.test(r.tail.join(' '))) return 'layout';
  return 'model';
}

// Field type for a fixed or layout member. Returns {t, raw:reason|null}.
function scalarT(c, text) {
  const be = (/\b(BE|LE)\b/.exec(text) || [])[1] === 'BE';
  const first = stripOffset(text).replace(/^(BE|LE)\b;?\s*/, '');
  const mk = t => be && ZS[t.t || t.base] > 1 ? {...t, be: true} : t;
  if (c.kind === 'prim') {
    if (c.t === 'bool') return {t: P('u8')};
    const w = /^([A-Z]\w+)\b(?!\s*(\||<<|::|\())/.exec(first);
    if (w && TYPES_PLAN.enums.has(w[1]) && !/[fc]/.test(c.t[0]) && ZS[c.t] >= 1) {
      const en = TYPES_PLAN.enums.get(w[1]);
      return {t: mk({k: en.flags ? 'flags' : 'enum', name: w[1], base: c.t})};
    }
    if (/^u(32|64)$/.test(c.t) && /^(float|f32|f64|double)\b/.test(first)) return {t: mk(P(c.t === 'u32' ? 'f32' : 'f64'))};
    return {t: mk(P(c.t))};
  }
  if (c.kind === 'named') {
    if (TYPES_PLAN.enums.has(c.name)) {
      const en = TYPES_PLAN.enums.get(c.name), t = {k: en.flags ? 'flags' : 'enum', name: c.name};
      return {t: be && ZS[baseOf(enumsByName[c.name].base)] > 1 ? {...t, be: true} : t};
    }
    if (TYPES_PLAN.structs.has(c.name)) return {t: {k: 'struct', name: c.name}};
    return null;
  }
  if (c.kind === 'carr') {
    const el = scalarT(c.of, text);
    if (!el) return null;
    const of = el.t.k === 'p' && !el.t.be ? el.t.t : el.t.k === 'struct' ? el.t.name : el.t;
    return {t: {k: 'arr', of, len: c.len}};
  }
  return null;
}
const ofOf = t => t.k === 'p' && t.be == null ? t.t : t.k === 'struct' ? t.name : t;
const UNSUP = /varint|LEB128|cstring|NUL-terminated|pad(ded)? to|padding|compress|encrypt|cipher|AES|typed value|layout selected|bytes? before end|zigzag|bit packing|bits? (\d+-\d+|wide)|FlatBuffers/i;
const PREFIX = /\b(?:(BE|LE)\s+)?(u8|i8|u16|i16|u32|i32|u64|i64)(?:\s+(BE|LE))?\s+(?:byte |element |entry |character )?(?:count|length|len)\b/;

function layoutMember(f, prev, text) {
  const c = cppType(f.type);
  const lead = clause(stripOffset(text));
  const fixed = scalarT(c, text);
  if (fixed && c.kind !== 'named' || fixed && fixed.t.k !== 'struct') return fixed;
  if (fixed) return fixed;                                        // nested struct
  const seen = name => prev.some(p => p.n === name);
  if (c.kind === 'vector' || c.kind === 'string') {
    if (UNSUP.test(lead)) return {raw: 'encoding not supported by the site model'};
    let count = null, be = false;
    const m = PREFIX.exec(lead);
    if (m) { count = m[2]; be = (m[1] || m[3]) === 'BE'; }
    else if (/until end\b|until the end|^rest\b|\brest of\b/i.test(lead)) count = 'eos';
    else { const k = /\b(?:count|length) = (\w+)\b/.exec(lead) || /^(\w+) bytes\b/.exec(lead); if (k && seen(k[1])) count = {field: k[1]}; }
    if (count == null) return {raw: 'no length rule the site can express'};
    if (c.kind === 'string') return {t: {k: 'str', len: count, ...(be ? {be: true} : {})}};
    const el = c.args[0];
    let of;
    if (el.kind === 'prim') of = el.t === 'bool' ? 'u8' : el.t;
    else if (el.kind === 'named' && (TYPES_PLAN.structs.has(el.name) || TYPES_PLAN.enums.has(el.name))) of = el.name;
    else return {raw: 'element type not supported by the site model'};
    const elBE = new RegExp(`\\bx\\s+${el.t || ''}\\s+BE\\b`).test(lead) || /count x \w+ BE/.test(lead);
    if (elBE && el.kind === 'prim') of = {k: 'p', t: of, be: true};
    return {t: {k: 'vec', of, count, ...(be ? {be: true} : {})}};
  }
  if (c.kind === 'optional') {
    const m = /only if (\w+) (==|!=|>=|<=|>|<) ('.'|0x[0-9A-Fa-f]+|-?\d+|[A-Z]\w*)\b/.exec(text);
    const inner = layoutMember({...f, type: c.args[0].text || f.type.replace(/^std::optional<(.*)>$/, '$1')}, prev, text.replace(/only if[^;]*;?/, ''));
    if (m && inner && inner.t && seen(m[1])) {
      const cf = prev.find(p => p.n === m[1]);
      if (cf.t.k === 'p' && !/^f/.test(cf.t.t)) {
        const v = m[3].startsWith("'") ? m[3].charCodeAt(1) : Number(m[3]);
        if (!Number.isNaN(v)) return {t: {k: 'opt', of: ofOf(inner.t), cond: {f: m[1], op: m[2], v}}};
      }
      // "only if flags == Crc" on an enum member: compare with the enumerator's value
      if (cf.t.k === 'enum' && m[2] === '==' || cf.t.k === 'enum' && m[2] === '!=') {
        const ev = /^[A-Z]/.test(m[3]) && enumsByName[cf.t.name] ? enumsByName[cf.t.name].values.find(x => x.n === m[3]) : null;
        if (ev) return {t: {k: 'opt', of: ofOf(inner.t), cond: {f: m[1], op: m[2], v: Number(ev.v)}}};
      }
    }
    return {raw: 'presence rule not expressible as a field condition'};
  }
  return {raw: 'type not supported by the site model'};
}

function cppText(q) { return q.replace(/\b(std|photon_transport|photon_msg|photon_ser|vrc_events|vrc_movement|vrc_fb|vrc_eac|vrc_join|vrc_osc|vrc_pipeline|unityfs)::/g, m => m === 'std::' ? 'std::' : ''); }
function verOf(text) {
  const V = String.raw`(?:archive v\d+|v\d+|CURRENT|HIST-\d+|R\d|Unity [\d.]+\w*|build \d+|\d{4}(?:\.\d+)*)`;
  const m = new RegExp(String.raw`\b((?:since|through) ${V}(?:,? through ${V})?)`).exec(text);
  return m ? m[1].trim() : null;
}
function evidenceOf(text) {
  const m = /\[seen:(\d+)\]/.exec(text); if (m) return `seen:${m[1]}`;
  const r = refsIn(text); if (r.length) return r[0].replace(/^docs\/protocol\//, '');
  if (/retail (client )?capture/.test(text)) return 'retail capture';
  return '';
}

const TYPES_PLAN = {enums: new Map(), structs: new Map()};

// ------------------------------------------------------------------------------------------
// Plan: which declarations become TYPES entries
// ------------------------------------------------------------------------------------------
const MACHINE_ENUMS = new Set();
for (const h of H) for (const d of h.decls) if (d.kind === 'var' && MACHINES[d.name]) {
  const el = recordsByName[/std::array<(\w+),/.exec(d.type)[1]];
  for (const f of el.fields) MACHINE_ENUMS.add(cppType(f.type).name);
}
const usedByField = new Set();
for (const h of H) for (const d of h.decls) if (d.kind === 'record' && !consumed.has(d.name))
  for (const f of d.fields) { const s = JSON.stringify(cppType(f.type)); for (const m of s.matchAll(/"name":"(\w+)"/g)) usedByField.add(m[1]); }
const skippedEnums = [];
for (const h of H) for (const d of h.decls) {
  if (d.kind === 'enum') {
    if (MACHINE_ENUMS.has(d.name) && !usedByField.has(d.name)) continue;        // on its machine page
    if (h.ns === 'vrc_pipeline' && d.name === 'PipelineMessageType') continue;   // the channel's message list
    if (!d.values.length) { skippedEnums.push([d.name, h]); continue; } // no members to show
    TYPES_PLAN.enums.set(d.name, {flags: flagsEnum(d), h});
  } else if (d.kind === 'record' && !consumed.has(d.name)) TYPES_PLAN.structs.set(d.name, {h, d});
}

// Sections: text of the rule-delimited comment block that precedes each line.
function sectionsOf(h) {
  const sec = []; let cur = '';
  const L = h.lines;
  for (let i = 0; i < L.length; i++) {
    if (/^\s*\/\/\s*[-=]{10,}/.test(L[i])) {
      const block = []; let j = i + 1;
      while (j < L.length && /^\s*\/\//.test(L[j]) && !/^\s*\/\/\s*[-=]{10,}/.test(L[j])) block.push(L[j].replace(/^\s*\/\/ ?/, '')), j++;
      if (j < L.length && /^\s*\/\/\s*[-=]{10,}/.test(L[j])) { cur = block.join(' '); for (let k = i; k <= j; k++) sec[k] = cur; i = j; continue; }
    }
    sec[i] = cur;
  }
  return sec;
}

// A table of constants (`inline constexpr T kX{...};` over a struct of scalars): the values, in member order.
function constantsOf(r, h) {
  if (!r.fields.every(f => cppType(f.type).kind === 'prim')) return null;
  const m = new RegExp(`^inline constexpr ${r.name} \\w+\\{([^{}]*)\\};`, 'm').exec(h.lines.join('\n'));
  const v = m && m[1].split(',').map(x => x.trim());
  return v && v.length === r.fields.length ? v : null;
}

function structEntry(r, h, section) {
  const cls = classify(r, section);
  const {lead: leadLines, src} = splitLead(r.lead);
  const leadText = linkify(joinLines(leadLines));
  const fields = []; let firstRaw = null; const notes = [];
  const consts = cls === 'model' ? constantsOf(r, h) : null;
  if (cls === 'union') {
    const z = r.fields.map(f => scalarT(cppType(f.type), memberText(f))).filter(Boolean)[0];
    fields.push({n: 'value', t: z ? z.t : P('u8'), d: r.fields.map(f => `<code>${esc(f.n)}</code> (<code>${esc(cppText(f.type))}</code>): ${linkify(memberText(f))}`).join('<br>'), src: ''});
    const st = statusOf(r.fields.map(memberText).join(' ')); if (st) fields[0].st = st;
  } else {
    for (const f of r.fields) {
      const text = memberText(f);
      const above = joinLines(f.above);
      let m;
      if (consts) m = scalarT(cppType(f.type), text) || {raw: 'type not supported by the site model'};
      else if (cls === 'model') m = {raw: 'model'};
      else if (cls === 'fixed') m = scalarT(cppType(f.type), text) || {raw: 'type not supported by the site model'};
      else m = layoutMember(f, fields, text);
      let d = linkify((above ? above + ' ' : '') + stripOffset(text));
      if (consts) d = `<b>${esc(consts[fields.length])}</b>${d ? ': ' + d : ''}`;
      const o = {n: f.n};
      if (m.raw) {
        o.t = RAW();
        if (!firstRaw && cls !== 'model') firstRaw = f.n;
        d += `${d ? ' ' : ''}<span class="raw">(<code>${esc(cppText(f.type))}</code> in the header; raw bytes here: ${m.raw})</span>`;
      } else o.t = m.t;
      if (cppType(f.type).kind === 'prim' && cppType(f.type).t === 'bool') d = `bool. ${d}`;
      o.d = d; o.src = evidenceOf(text);
      const st = statusOf(text); if (st) o.st = st;
      const v = verOf(text); if (v) o.ver = v;
      fields.push(o);
    }
  }
  let lead = leadText || `Structure in <code>${esc(h.file)}</code>.`;
  if (consts) lead += ' <b>Not a byte layout:</b> a table of constants; each description starts with the value. Offsets and generated readers only reflect the C++ member order.';
  else if (cls === 'model') lead += ' <b>Not a byte layout:</b> the members are ' + (
    /TypeTree|Unity\b|class \d/.test(r.lead.join(' ') + section) ? 'TypeTree fields found by name' :
    r.fields.some(f => /^slot \d/.test(memberText(f))) ? 'FlatBuffers table fields found by slot' :
    r.fields.every(f => /^tag = /.test(memberText(f))) ? 'alternatives selected by a tag' :
    /from the last byte/.test(r.lead.join(' ')) ? 'read from the last byte backwards' :
    r.fields.some(f => /^"/.test(memberText(f))) ? 'JSON keys' :
    r.fields.some(f => /^query |^Sec-|^"Host/.test(memberText(f))) ? 'request parts' : 'entries looked up by key or index') +
    ', so each is shown as raw bytes and the generated readers do not decode them.';
  else if (cls === 'union') lead += ' <b>A union:</b> its members overlay the same bytes, listed together in one field; the generated code reads the bytes once.';
  else if (firstRaw) lead += ` <b>Partly supported:</b> <code>${esc(firstRaw)}</code> uses an encoding the site cannot model (described on the field), so it is shown as raw bytes and the generated readers stop there.`;
  const be = fields.some(f => f.t.be) ? fields.every(f => !(ZS[f.t.t || f.t.base] > 1) || f.t.be) ? 'Big-endian' : 'Mixed, BE members marked' : 'Little-endian';
  const size = cls === 'fixed' || cls === 'union' ? sizeOfFields(fields) : null;
  const conf = fields.filter(f => !f.st).length;
  const facts = [
    ['Size', size != null ? `0x${size.toString(16).toUpperCase().padStart(2, '0')} (fixed)` : cls === 'model' ? 'not a byte layout' : 'variable'],
    ['Byte order', cls === 'model' ? 'n/a' : be],
    ['Uncertain or TODO', `${fields.length - conf} of ${fields.length} fields`],
    ['Header', `${h.file}:${r.line}`],
  ];
  const e = {kind: 'struct', group: h.group, file: h.file, line: r.line, lead, facts, fields, notes, sources: src.length ? src : topSources(h), refs: [], history: historyFor(h, r.name)};
  if (size != null) e.size = size;
  if (r.tparams) e.lead += ` Template parameters: <code>${r.tparams.join(', ')}</code>.`;
  return e;
}
function tsz(t) {
  if (t.k === 'p') return ZS[t.t];
  if (t.k === 'enum' || t.k === 'flags') return ZS[t.base || baseOf(enumsByName[t.name].base)];
  if (t.k === 'arr') { const of = typeof t.of === 'string' ? (ZS[t.of] ? P(t.of) : {k: 'struct', name: t.of}) : t.of; const z = tsz(of); return z == null ? null : z * t.len; }
  if (t.k === 'struct') return TYPES[t.name] ? TYPES[t.name].size ?? null : null;
  return null;
}
function sizeOfFields(F) { let n = 0; for (const f of F) { const z = tsz(f.t); if (z == null) return null; n += z; } return n; }

// ------------------------------------------------------------------------------------------
// Build TYPES (fixed structs after the types they contain)
// ------------------------------------------------------------------------------------------
LINKABLE = new Set([...TYPES_PLAN.enums.keys(), ...TYPES_PLAN.structs.keys()]);
for (const h of H) for (const d of h.decls) if (d.kind === 'enum' && TYPES_PLAN.enums.has(d.name)) TYPES[d.name] = enumEntry(d, h);
const pendingStructs = [...TYPES_PLAN.structs.entries()];
const sectionCache = new Map(H.map(h => [h.file, sectionsOf(h)]));
for (let pass = 0; pendingStructs.length && pass < 20; pass++) {
  for (let i = 0; i < pendingStructs.length; i++) {
    const [name, {h, d}] = pendingStructs[i];
    const deps = d.fields.map(f => JSON.stringify(cppType(f.type))).join(' ').match(/"name":"(\w+)"/g) || [];
    if (deps.some(x => { const n = x.slice(8, -1); return n !== name && TYPES_PLAN.structs.has(n) && !TYPES[n]; })) continue;
    TYPES[name] = structEntry(d, h, sectionCache.get(h.file)[d.line - 1] || '');
    pendingStructs.splice(i--, 1);
  }
}
for (const [name, {h, d}] of pendingStructs) TYPES[name] = structEntry(d, h, sectionCache.get(h.file)[d.line - 1] || '');

// ------------------------------------------------------------------------------------------
// Examples: std::bit_cast checks in *_example namespaces (real bytes only)
// ------------------------------------------------------------------------------------------
const hexBytes = s => [...s.matchAll(/0x([0-9A-Fa-f]{1,2})\b/g)].map(m => parseInt(m[1], 16));
function readNum(B, off, t, be) {
  const z = ZS[t]; const b = B.slice(off, off + z); if (be) b.reverse();
  const dv = new DataView(Uint8Array.from(b).buffer);
  switch (t) {
    case 'u8': case 'char': return BigInt(dv.getUint8(0)); case 'i8': return BigInt(dv.getInt8(0));
    case 'u16': return BigInt(dv.getUint16(0, true)); case 'i16': return BigInt(dv.getInt16(0, true));
    case 'u32': return BigInt(dv.getUint32(0, true)); case 'i32': return BigInt(dv.getInt32(0, true));
    case 'u64': return dv.getBigUint64(0, true); case 'i64': return dv.getBigInt64(0, true);
    case 'f32': return dv.getFloat32(0, true); case 'f64': return dv.getFloat64(0, true);
  }
}
// Shortest decimal that reads back as the same float (f32 or f64), so generated checks compare equal.
const fmtFloat = (x, f32 = true) => {
  if (Object.is(x, -0)) return '-0';
  for (let p = 1; p <= 17; p++) { const s = String(Number(x.toPrecision(p))); if ((f32 ? Math.fround(Number(s)) : Number(s)) === x) return s; }
  return String(x);
};
function describe(t, B, off, outerBE) {
  const be = t.be ?? outerBE;
  if (t.k === 'p') { const v = readNum(B, off, t.t, be && ZS[t.t] > 1); return typeof v === 'number' ? fmtFloat(v, t.t === 'f32') : String(v); }
  if (t.k === 'enum' || t.k === 'flags') {
    const ty = TYPES[t.name], base = t.base || ty.base, v = readNum(B, off, base, be && ZS[base] > 1);
    if (t.k === 'enum') { const m = ty.values.find(x => BigInt(x.v) === BigInt.asIntN(64, v) || BigInt(x.v) === v); return m ? `${v} ${m.n}` : String(v); }
    const names = ty.values.filter(x => (BigInt(x.v) & v) === BigInt(x.v)).map(x => x.n);
    return `0x${v.toString(16).toUpperCase().padStart(ZS[base] * 2, '0')}${names.length ? ' ' + names.join(' | ') : ''}`;
  }
  if (t.k === 'arr') {
    const of = typeof t.of === 'string' ? (ZS[t.of] ? P(t.of) : {k: 'struct', name: t.of}) : t.of; const z = tsz(of);
    return Array.from({length: t.len}, (_, i) => describe(of, B, off + i * z, be)).join(' ');
  }
  if (t.k === 'struct') {
    const ty = TYPES[t.name]; let o = off;
    return '{' + ty.fields.map(f => { const s = `${f.n} ${describe(f.t, B, o, false)}`; o += tsz(f.t); return s; }).join(', ') + '}';
  }
  return '';
}
for (const h of H) for (const d of h.decls) {
  if (d.kind !== 'var' || !/bit_cast/.test(d.text)) continue;
  const m = /bit_cast<([\w:]+)>\((\w+|std::array<[^>]*>\{[\s\S]*?\})\)/.exec(d.text);
  if (!m) continue;
  const name = unqual(m[1]);
  const ty = TYPES[name];
  if (!ty || ty.kind !== 'struct' || ty.example || ty.size == null) continue;
  let bytes;
  if (/^\w+$/.test(m[2])) {
    const bv = h.decls.find(x => x.kind === 'var' && x.name === m[2] && x.line < d.line && x.line > d.line - 12);
    if (!bv) continue;
    bytes = hexBytes(bv.text.slice(bv.text.indexOf('{')));
  } else bytes = hexBytes(m[2].slice(m[2].indexOf('{')));
  if (bytes.length !== ty.size) continue;
  const ns = h.decls.filter(x => x.kind === 'ns' && x.line <= d.line && x.end >= d.line).pop();
  const ranges = {}, values = {}; let off = 0;
  for (const f of ty.fields) {
    const z = tsz(f.t); ranges[f.n] = [off, z];
    values[f.n] = describe(f.t, bytes, off, false);
    off += z;
  }
  ty.example = {file: `${ns ? ns.comment : h.file}`, by: `static_assert checks in ${h.file}:${d.line}`,
    hex: bytes.map(b => b.toString(16).toUpperCase().padStart(2, '0')).join(' '), ranges, values};
}

// ------------------------------------------------------------------------------------------
// State machines
// ------------------------------------------------------------------------------------------
const firstClause = s => s.split(/[;:(]|\.\s|, then\b/)[0].trim();
function machine(h, v) {
  const cfg = MACHINES[v.name];
  const el = recordsByName[/std::array<(\w+),/.exec(v.type)[1]];
  const [SE, EE] = [cppType(el.fields[0].type).name, cppType(el.fields[1].type).name];
  const se = enumsByName[SE], ee = enumsByName[EE];
  const rows = []; let pending = [];
  for (const raw of v.text.split('\n').slice(1)) {
    const s = raw.trim();
    if (s.startsWith('//')) { pending.push(s.replace(/^\/\/\s?/, '')); continue; }
    const m = /\{\s*\w+::(\w+),\s*\w+::(\w+),\s*\w+::(\w+)\s*\}/.exec(s);
    if (!m) continue;
    const tail = s.includes('//') ? s.slice(s.indexOf('//') + 2).trim() : '';
    const c = joinLines([...pending, tail]);
    rows.push({f: m[1], e: m[2], t: m[3], c}); pending = [];
  }
  const evDir = n => {
    const c = joinLines(ee.values.find(x => x.n === n).c);
    if (/\b(C->S|client sends|sent|Called|calls|client opens|client closes)\b/i.test(firstClause(c)) || /Sent$|Called$/.test(n)) return 'C';
    if (/\b(S->C|from the server|arrived|answers|response|received|returned|returns)\b/i.test(c) || /Received$|Ok$|Response$|Failed$|Rejected$|Expired$/.test(n)) return 'S';
    return 'local';
  };
  const reach = new Set([cfg.initial || se.values[0].n]);
  for (let changed = true; changed;) { changed = false; for (const r of rows) if (reach.has(r.f) && !reach.has(r.t)) { reach.add(r.t); changed = true; } }
  const initial = se.values[0].n;
  const valued = se.values.some((x, i) => Number(x.v) !== i) || TYPES[SE];
  const states = se.values.filter(x => reach.has(x.n)).map(x => ({n: x.n, c: firstClause(joinLines(x.c)), ...(valued ? {v: Number(x.v)} : {}), ...(rows.some(r => r.f === x.n) ? {} : {final: true})}));
  const events = ee.values.map(x => ({n: x.n, c: firstClause(joinLines(x.c)), ...(TYPES[EE] ? {v: Number(x.v)} : {})}));
  const trs = rows.map(r => {
    const unc = /\[uncertain\]\s*([^.]*)/.exec(r.c);
    const refs = refsIn(r.c).map(x => x.replace(/^docs\/protocol\//, ''));
    const d = evDir(r.e);
    return {f: r.f, e: r.e, t: r.t, trig: d === 'local' ? 'local' : `${d} ${firstClause(joinLines(ee.values.find(x => x.n === r.e).c)).slice(0, 48)}`,
      ...(unc ? {cond: '[uncertain] ' + unc[1].trim()} : {}), ev: refs.join('; ') || (r.c ? clip(r.c, 60) : 'header')};
  });
  const notes = [];
  const dropped = se.values.filter(x => !reach.has(x.n));
  // comment lines right after the table
  const after = []; for (let i = v.end; i < h.lines.length && /^\s*\/\//.test(h.lines[i]); i++) after.push(h.lines[i].replace(/^\s*\/\/\s?/, ''));
  const unknown = [];
  const todoText = joinLines(after);
  for (const l of after) {
    const m = /^\s*-\s+(\w+) \+ ([^:(]+?)\s*(?:[:(]|$)(.*)$/.exec(l);
    if (!m || !states.some(s => s.n === m[1])) continue;
    // "- State + event (aside): text" -> d = "text (aside)"
    let rest = l.slice(l.indexOf(m[2]) + m[2].length).trim(), aside = '';
    if (rest[0] === '(') { let dep = 0, j = 0; for (; j < rest.length; j++) { if (rest[j] === '(') dep++; else if (rest[j] === ')' && !--dep) break; } aside = rest.slice(1, j); rest = rest.slice(j + 1); }
    rest = rest.replace(/^\s*:\s*/, '').trim();
    unknown.push({s: m[1], e: m[2].trim(), trig: 'S', d: esc(rest), aside, ev: refsIn(l).join('; ') || 'header TODO'});
  }
  // continuation lines of unknown items
  if (unknown.length) {
    let cur = null;
    for (const l of after) {
      const m = /^\s*-\s+(\w+) \+ /.exec(l);
      if (m) cur = unknown.find(u => u.s === m[1] && l.includes(u.e)); else if (/^\s*-\s/.test(l)) cur = null;
      else if (cur && /^\s{2,}/.test(l)) cur.d += ' ' + esc(l.trim());
    }
    for (const u of unknown) { u.d = (u.d + (u.aside ? ` (${esc(u.aside)})` : '')).trim() || 'not recorded'; delete u.aside; }
    for (const u of unknown) if (!u.ev || u.ev === 'header TODO') { const r = refsIn(u.d); if (r.length) u.ev = r.join('; '); }
  }
  if (todoText) notes.push(['TODO after the table', linkify(todoText)]);
  for (const x of dropped) notes.push([x.n, `In <code>${se.name}</code> (value ${x.v}) but not shown: no documented transition reaches it (the header asserts <code>!reachable(${se.name}::${x.n})</code>). ${linkify(joinLines(x.c))}`]);
  const stateLead = splitLead(se.lead), tableLead = joinLines(v.lead);
  const ignored = (/Pairs not listed: ([^.]*(\([^)]*\))?)/.exec(tableLead) || [])[1] || 'not listed: unknown';
  const sources = [...stateLead.src, ...refsIn(joinLines(rows.map(r => r.c))).slice(0, 6).map(x => [x, 'transition evidence'])];
  return {key: cfg.key, page: {
    kind: 'sm', group: h.group, title: cfg.title, file: h.file, line: v.line,
    enumName: SE, base: baseOf(se.base), evEnum: EE, initial, owner: h.title, holder: `${h.ns}::${SE}`,
    rev: `${h.file}:${v.line} ${v.name}`, ignored,
    lead: `${linkify(joinLines(stateLead.lead))} Transitions from <code>${esc(v.name)}</code>; ${esc(tableLead.replace(/^Observed transitions\.\s*/, '').trim().replace(/^[A-Z](?=[a-z])/, c => c.toLowerCase()) || 'pairs not listed are unknown')}.`.replace(/\.\./g, '.'),
    states, events, trs, unknown, notes, sources: sources.length ? sources : topSources(h), refs: [], history: historyFor(h, SE),
  }};
}
for (const h of H) for (const d of h.decls) if (d.kind === 'var' && MACHINES[d.name]) {
  const {key, page} = machine(h, d); PAGES[key] = page;
}

// ------------------------------------------------------------------------------------------
// WebSocket channels
// ------------------------------------------------------------------------------------------
// Pipeline (JSON): message list from PipelineMessageType + kPipelineTypeNames, shapes from the structs.
{
  const h = H.find(x => x.ns === 'vrc_pipeline');
  const en = enumsByName.PipelineMessageType;
  const names = h.decls.find(x => x.name === 'kPipelineTypeNames');
  const wire = [...names.text.slice(names.text.indexOf('{{')).matchAll(/"([^"]+)"/g)].map(m => m[1]);
  const shapes = {};
  const jsonT = (q, text) => {
    const c = cppType(q); let opt = false, x = c;
    if (c.kind === 'optional') { opt = true; x = c.args[0]; }
    let t;
    if (x.kind === 'string') t = 'string';
    else if (x.kind === 'prim') t = /\bbool\b/.test(text) ? 'bool' : x.t === 'u8' ? 'u32' : {u16: 'u32', i16: 'i32', u32: 'u32', i32: 'i32', u64: 'u64', i64: 'i64', f32: 'f64', f64: 'f64'}[x.t];
    else if (x.kind === 'vector' && x.args[0].kind === 'string') t = 'string[]';
    else t = null;
    return {t, opt};
  };
  const extraNotes = [];
  for (const d of h.decls) if (d.kind === 'record') {
    const F = [];
    for (const f of d.fields) {
      const text = joinLines(f.c);
      const k = /^"([^"]+)"/.exec(text);
      const {t, opt} = jsonT(f.type, text);
      if (!k || !t) { extraNotes.push([`${d.name}.${f.n}`, `${linkify(text)} (<code>${esc(cppText(f.type))}</code>; not a single JSON key, so not in the shape)`]); continue; }
      const rest = text.slice(k[0].length).replace(/^[:\s]+/, '');
      const o = {n: k[1], t, c: clip(rest, 60) || k[1], d: linkify(rest) || esc(k[1])};
      if (opt) o.opt = true;
      const st = statusOf(text); if (st) o.st = st;
      F.push(o);
    }
    shapes[d.name] = F;
  }
  const msgs = en.values.map((v, i) => {
    const text = joinLines(v.c);
    const body = (/;\s*(Pipeline\w+)/.exec(text) || [])[1];
    const vrcx = /VRCX only/.test(text);
    return {op: wire[i], n: v.n, dir: 's', body: body || firstClause(text.replace(/^"[^"]+":?\s*/, '')) || 'see note', when: firstClause(text.replace(/^"[^"]+":?\s*/, '')) || 'server event',
      valid: 'connected', c: clip(text.replace(/^"[^"]+":?\s*/, ''), 70), ...(vrcx ? {todo: false} : {})};
  });
  msgs.push({op: 'heartbeat', n: 'Heartbeat', dir: 'c', body: 'PipelineHeartbeat', when: 'every 30 s, C# wrapper only [uncertain]', valid: 'connected', c: '[uncertain] vrchatapi-csharp only'});
  for (const m of msgs) if (m.todo === false) delete m.todo;
  const top = h.top;
  const leadE = splitLead(en.lead);
  const page = {
    kind: 'ws', group: h.group, title: 'pipeline WebSocket', file: h.file, line: en.line, format: 'json', opField: 'type',
    url: 'wss://pipeline.vrchat.cloud/?authToken=<auth cookie>', host: 'pipeline.vrchat.cloud', path: '/', proto: null, header: null, sm: null,
    framing: 'text frames, one JSON object {"type", "content"} per frame; content is a JSON document serialized into a string',
    opEnum: 'PipelineMessageType', opBase: 'u8', keepalive: 'none from the server; C# wrapper heartbeat every 30 s [uncertain]',
    lead: linkify(joinLines(top.Format || [])) + ' ' + linkify(joinLines(leadE.lead)),
    msgs, shapes, notes: [
      ...['Connect', 'Transport', 'Direction', 'Reconnect', 'Covers', 'Order'].filter(k => top[k]).map(k => [k, linkify(joinLines(top[k]))]),
      ...extraNotes],
    sources: topSources(h), refs: [], history: historyOf(h).slice(0, 3),
  };
  PAGES.pipeline = page;
}
// Photon realtime over WebSocket (binary): PhotonWebSocketConnect + PhotonMessageType.
{
  const h = H.find(x => x.ns === 'photon_transport');
  const ws = recordsByName.PhotonWebSocketConnect, en = enumsByName.PhotonMessageType;
  const BODY = {Init: 'PhotonTokenInitRequest', InitResponse: 'PhotonInitResponse', Operation: 'PhotonOperationRequest', OperationResponse: 'PhotonOperationResponse',
    Event: 'PhotonEventData', DisconnectReason: 'PhotonDisconnectMessage', InternalOperationRequest: 'PhotonOperationRequest', InternalOperationResponse: 'PhotonOperationResponse'};
  const msgs = en.values.map(v => {
    const text = joinLines(v.c);
    const dir = /^C->S/.test(text) ? 'c' : 's';
    const named = (/;\s*(Photon\w+)\s*$/.exec(text) || [])[1];
    const body = BODY[v.n] && TYPES[BODY[v.n]] ? BODY[v.n] : named && TYPES[named] ? named : firstClause(text.replace(/^(C->S|S->C),?\s*/, '')) || 'raw bytes';
    return {op: Number(v.v), n: v.n, dir, body, when: firstClause(text.replace(/^(C->S|S->C),?\s*/, '')) || (dir === 'c' ? 'client request' : 'server message'),
      valid: 'connected', c: clip(text, 70)};
  });
  const wsLead = splitLead(leadingComment(h.lines, ws.line));
  const lead = joinLines(wsLead.lead);
  PAGES['photon-wss'] = {
    kind: 'ws', group: h.group, title: 'Photon over WebSocket', file: h.file, line: ws.line,
    url: 'wss://<NameServer or Master address>/?libversion=5.1.17.0&app=<AppId>', host: 'ns.photonengine.io', path: '/', proto: 'GpBinaryV18', header: 'PhotonMessageHeader', sm: null,
    framing: 'binary frames only; every frame is one PhotonMessageHeader (F3, type) plus body, no eNet commands, no CRC, no TCP frame',
    opEnum: 'PhotonMessageType', opBase: 'u8', keepalive: 'InternalOperationRequest op 1 ping {1: clientTime}',
    lead: `${linkify(lead)} The message type is byte 1 of <a href="#/PhotonMessageHeader">PhotonMessageHeader</a> (bit 7 marks a payload-encrypted body).`,
    msgs, notes: ws.fields.map(f => [f.n, `${linkify(joinLines(f.c))} (<code>${esc(cppText(f.type))}</code>)`]),
    sources: wsLead.src, refs: [['PhotonWebSocketConnect', 'PhotonWebSocketConnect']], history: historyFor(h, 'PhotonWebSocketConnect'),
  };
}

// ------------------------------------------------------------------------------------------
// Notes: header top block, loose comment blocks and constants, attached to an entry
// ------------------------------------------------------------------------------------------
const noteHtml = lines => {
  // prose lines are joined into paragraphs; list items ("1." / "-") start a new line;
  // column tables and hex dumps (runs of 3+ spaces inside the line) stay as code lines
  const out = []; let para = [];
  const flush = () => { if (para.length) out.push(linkify(joinLines(para))); para = []; };
  for (const l of lines) {
    const t = l.trim();
    if (!t) { flush(); continue; }
    if (/^([0-9A-Fa-f]{2}\s){3,}/.test(t) || /\S\s{3,}\S/.test(t) || /^[{}]/.test(t)) { flush(); out.push(`<code>${esc(t)}</code>`); continue; }
    if (/^(\d+[.)]|[-*])\s/.test(t)) flush();
    para.push(t);
  }
  flush();
  return out.join('<br>');
};
for (const h of H) {
  const keys = new Set();
  const entries = [];
  for (const d of h.decls) {
    const k = d.kind === 'var' && MACHINES[d.name] ? MACHINES[d.name].key : (d.kind === 'enum' || d.kind === 'record') && TYPES[d.name] ? d.name : null;
    if (k) { entries.push([d.line, k]); keys.add(k); }
  }
  if (h.ns === 'vrc_pipeline') entries.push([enumsByName.PipelineMessageType.line, 'pipeline']);
  if (h.ns === 'photon_transport') entries.push([recordsByName.PhotonWebSocketConnect.line, 'photon-wss']);
  entries.sort((a, b) => a[0] - b[0]);
  const target = (line, forward) => {
    if (forward) { const n = entries.find(e => e[0] > line); if (n) return n[1]; }
    const p = entries.filter(e => e[0] <= line).pop(); return p ? p[1] : entries[0][1];
  };
  const add = (key, label, html) => { const e = TYPES[key] || PAGES[key]; if (html) e.notes.push([label, html]); };
  // header top block -> anchor
  for (const k of h.order) if (!['Sources', 'History'].includes(k) && !(h.ns === 'vrc_pipeline')) add(h.anchor, `Header ${k}`, noteHtml(h.top[k]));
  // consumed lines
  const used = new Array(h.lines.length + 2).fill(false);
  let topEnd = 0; while (topEnd < h.lines.length && /^\s*\/\//.test(h.lines[topEnd])) used[++topEnd] = true;
  for (const d of h.decls) {
    const start = d.kind === 'var' || d.kind === 'ns' ? d.line : d.line;
    for (let i = start; i <= (d.end || d.line); i++) used[i] = true;
    const lead = d.lead ? d.lead.length : 0;
    for (let i = d.line - lead; i < d.line; i++) used[i] = true;
    if (d.kind === 'record' || d.kind === 'enum') for (let i = d.line; i <= d.end; i++) used[i] = true;
  }
  // loose comment blocks
  const L = h.lines; let i = topEnd;
  while (i < L.length) {
    if (used[i + 1] || !/^\s*\/\//.test(L[i]) || /^\s*\/\/\s*[-=]{10,}\s*$/.test(L[i])) { i++; continue; }
    const start = i; const block = [];
    while (i < L.length && !used[i + 1] && /^\s*\/\//.test(L[i]) && !/^\s*\/\/\s*[-=]{10,}\s*$/.test(L[i])) block.push(L[i].replace(/^\s*\/\/ ?/, '')), i++;
    const afterRule = start > 0 && /^\s*\/\/\s*[-=]{10,}\s*$/.test(L[start - 1]);
    if (afterRule) continue;   // section titles: the structs below repeat what matters
    const text = block.join(' ');
    const label = /^Example\b/.test(block[0]) ? 'Example (comment)' : /^TODO\b/.test(block[0]) ? 'TODO' : 'Note';
    add(target(start + 1, false), label + ` (${h.file}:${start + 1})`, noteHtml(block));
  }
  // constants and tables that are not machines or examples
  for (const d of h.decls) {
    if (d.kind !== 'var' || MACHINES[d.name] || d.inNs && /_examples?$/.test(d.inNs) || d.name === 'kPipelineTypeNames') continue;
    const lead = d.lead ? d.lead : [];
    const body = d.text.split('\n').map(s => s.replace(/^\s+/, '')).filter(s => s && !/^\}\};?$/.test(s));
    const html = (lead.length ? linkify(joinLines(lead)) + '<br>' : '') + body.map(s => `<code>${esc(s)}</code>`).join('<br>');
    add(target(d.line, false), `${d.name} (${h.file}:${d.line})`, html);
  }
  // enums left out of TYPES
  for (const [n, hh] of skippedEnums) if (hh === h) {
    const e = enumsByName[n];
    const commented = e.h.lines.slice(e.line, e.end - 1).map(s => s.trim().replace(/^\/\/\s?/, '')).filter(Boolean);
    add(target(e.line, false), `${n} (${h.file}:${e.line})`, `Enum with no defined members, so it has no page: ${linkify(joinLines(e.lead))}<br>${commented.map(s => `<code>${esc(s)}</code>`).join('<br>')}`);
  }
}

// ------------------------------------------------------------------------------------------
// Referenced by
// ------------------------------------------------------------------------------------------
const tnames = t => !t || typeof t !== 'object' ? (typeof t === 'string' ? [t] : []) : [t.name, ...tnames(t.of)].filter(Boolean);
for (const [n, ty] of Object.entries(TYPES)) if (ty.fields) for (const f of ty.fields) for (const r of tnames(f.t)) if (TYPES[r] && r !== n) {
  if (!TYPES[r].refs.some(x => x[1] === n)) TYPES[r].refs.push([`${n}.${f.n}`, n]);
}
for (const [k, p] of Object.entries(PAGES)) {
  if (p.kind === 'ws') for (const m of p.msgs) if (TYPES[m.body] && !TYPES[m.body].refs.some(x => x[1] === k)) TYPES[m.body].refs.push([`${p.title}: ${m.n}`, k]);
  if (p.kind === 'ws' && p.header && TYPES[p.header]) TYPES[p.header].refs.push([p.title, k]);
  if (p.kind === 'sm' && TYPES[p.enumName]) TYPES[p.enumName].refs.push([p.title, k]);
}
TYPES.PhotonWebSocketConnect.refs.push(['Photon over WebSocket', 'photon-wss']);
for (const ty of Object.values(TYPES)) {
  ty.refs.sort((a, b) => a[0].localeCompare(b[0]));
  ty.facts = ty.facts.map(f => f[0] === 'Header' ? f : f);
  if (ty.kind !== 'struct') ty.facts.splice(3, 0, ['Used by', ty.refs.map(r => r[0]).slice(0, 2).join(', ') || 'no field']);
}

// ------------------------------------------------------------------------------------------
// HTTP pages (generated by tools/gen_api.py)
// ------------------------------------------------------------------------------------------
if (!fs.existsSync(HTTP_JS)) { console.error(`missing ${path.relative(ROOT, HTTP_JS)}: run python tools/gen_api.py first`); process.exit(1); }
const httpJs = fs.readFileSync(HTTP_JS, 'utf8').replace(/\r\n/g, '\n').replace(/^export const /gm, 'const ');
const httpGroups = new Function(httpJs + '\nreturn {HTTP_GROUPS, keys: Object.keys(HTTP_PAGES)};')();

// ------------------------------------------------------------------------------------------
// Groups, nav, site
// ------------------------------------------------------------------------------------------
const GROUPS = [];
for (const h of H) {
  const items = [];
  for (const d of h.decls) {
    if ((d.kind === 'enum' || d.kind === 'record') && TYPES[d.name] && TYPES[d.name].group === h.group) items.push([d.line, d.name]);
    if (d.kind === 'var' && MACHINES[d.name]) items.push([d.line, MACHINES[d.name].key]);
  }
  if (h.ns === 'vrc_pipeline') items.push([0, 'pipeline']);
  if (h.ns === 'photon_transport') items.push([recordsByName.PhotonWebSocketConnect.line, 'photon-wss']);
  items.sort((a, b) => a[0] - b[0]);
  const keys = items.map(x => x[1]);
  const ai = keys.indexOf(h.anchor); if (ai > 0) { keys.splice(ai, 1); keys.unshift(h.anchor); }
  GROUPS.push([h.group, h.title, keys]);
}
const NAV = [['Overview', ''], ['Photon', 'PhotonPacketHeader'], ['VRChat', 'VrcEventCode'], ['Join', 'join'],
  ['Auth', 'auth-login'], ['Attestation', 'AttestStep'], ['Anti-cheat', 'eac-session'],
  ['OSC', 'OscMessage'], ['Pipeline', 'pipeline'], ['Unity', 'BundleHeader'], ['REST API', httpGroups.HTTP_GROUPS[0][2][0]]];
const SITE = {
  name: 'VRChat Ground-Truth Docs', version: '1936', tag: 'reference', sub: 'reverse-engineered protocols and formats · VRChat build 1936',
  compile: 'clang++ and g++, -std=c++20 -Werror (tools/check_headers.sh)',
  evidence: 'seen:N = observed in N captures · x.md = docs/protocol/x.md · retail capture = retail client capture',
  ns: 'VrcGroundTruth', goPkg: 'vrcapi', src: REPO,
  lead: `How VRChat talks to its servers and what it ships: the Photon realtime stack (<a href="#/PhotonPacketHeader">transport</a>, ` +
    `<a href="#/P18TypedValue">serialization</a>, <a href="#/PhotonEnvelope">messages</a>), <a href="#/VrcEventCode">VRChat events</a> and ` +
    `<a href="#/VrcMovePayload">movement</a>, the <a href="#/join">join sequence</a>, <a href="#/auth-login">login &amp; 2FA and token attestation</a> ` +
    `(the <a href="#/AttestStep">full attestation traffic</a> by which <a href="#/AttestationProvider">each platform mints a device-integrity token</a> to pass the join gate) ` +
    `and the <a href="#/eac-session">anti-cheat relay</a>, ` +
    `<a href="#/OscMessage">OSC</a>, the <a href="#/pipeline">pipeline WebSocket</a>, <a href="#/BundleHeader">Unity asset bundles</a> and the ` +
    `<a href="#/${httpGroups.HTTP_GROUPS[0][2][0]}">REST API</a>. Every page is generated from the C++ headers in <code>docs/formats/</code>, ` +
    `which are the source of truth. The investigation notes and dated captures behind them are in the <a href="notes/">research notes</a>. ` +
    `For building worlds and avatars see the official <a href="https://creators.vrchat.com/">Creator Docs</a>; for REST guides and SDKs see <a href="https://vrchat.community/">vrchat.community</a>. ` +
    `Not affiliated with or endorsed by VRChat Inc.`,
};

// ------------------------------------------------------------------------------------------
// Serialize and write
// ------------------------------------------------------------------------------------------
function lit(v) {
  if (typeof v === 'bigint') return (v < 0n ? '-0x' + (-v).toString(16).toUpperCase() : '0x' + v.toString(16).toUpperCase()) + 'n';
  if (Array.isArray(v)) return '[' + v.map(lit).join(',') + ']';
  if (v && typeof v === 'object') return '{' + Object.entries(v).filter(([, x]) => x !== undefined).map(([k, x]) => (/^[A-Za-z_$][\w$]*$/.test(k) ? k : JSON.stringify(k)) + ':' + lit(x)).join(',') + '}';
  return JSON.stringify(v);
}
const tpl = fs.readFileSync(TEMPLATE, 'utf8').replace(/\r\n/g, '\n');
const a = tpl.indexOf('const TYPES = {'), b = tpl.indexOf('/* ===================== helpers');
if (a < 0 || b < 0) throw new Error('template markers not found');
const data = [
  '// Generated by tools/site/build.mjs from docs/formats/*.hpp; do not edit.',
  'const TYPES = {', ...Object.entries(TYPES).map(([k, v]) => ` ${k}: ${lit(v)},`), '};',
  `const SITE = ${lit(SITE)};`,
  httpJs.trim(),
  'const PAGES = {', ...Object.entries(PAGES).map(([k, v]) => ` ${JSON.stringify(k)}: ${lit(v)},`), ' ...HTTP_PAGES,', '};',
  `const GROUPS = [...${lit(GROUPS)}, ...HTTP_GROUPS];`,
  `const NAV = ${lit(NAV)};`, '', ''].join('\n');
const html = tpl.slice(0, a) + data + tpl.slice(b);
fs.mkdirSync(path.dirname(OUT), {recursive: true});
fs.writeFileSync(OUT, html);
console.log(`web/index.html: ${Object.keys(TYPES).length} types, ${Object.keys(PAGES).length + httpGroups.keys.length} pages ` +
  `(${httpGroups.keys.length} http, ${Object.values(PAGES).filter(p => p.kind === 'ws').length} ws, ${Object.values(PAGES).filter(p => p.kind === 'sm').length} sm)`);

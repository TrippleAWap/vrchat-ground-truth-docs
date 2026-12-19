/* Interactive join-flow diagram: phase tabs + example payloads.
 * Reads a JSON blob embedded in each .joinflow element and renders tabs,
 * a per-phase mini sequence (SVG) and example request/response payloads.
 * Degrades to the <pre> fallback when JS is off. */
(function () {
  "use strict";
  var NS = "http://www.w3.org/2000/svg";
  var LANE = {
    client: ["Client", "--c-client"],
    api: ["VRChat API", "--c-api"],
    photon: ["Photon", "--c-photon"],
    gameserver: ["GameServer", "--c-photon"],
    eos: ["EOS / EAC", "--c-eos"]
  };

  function el(tag, attrs, parent, txt) {
    var e = document.createElementNS(NS, tag);
    for (var k in attrs) e.setAttribute(k, attrs[k]);
    if (txt != null) e.textContent = txt;
    if (parent) parent.appendChild(e);
    return e;
  }
  function h(tag, cls, txt) {
    var e = document.createElement(tag);
    if (cls) e.className = cls;
    if (txt != null) e.textContent = txt;
    return e;
  }
  function laneName(k) { return (LANE[k] || [k, "--c-client"])[0]; }
  function laneVar(k) { return "var(" + (LANE[k] || [k, "--c-client"])[1] + ")"; }

  function sequence(seq) {
    // distinct participants in first-seen order
    var order = [];
    seq.forEach(function (m) {
      [m[0], m[1]].forEach(function (p) { if (order.indexOf(p) < 0) order.push(p); });
    });
    var W = 440, pad = 56;
    var step = order.length > 1 ? (W - pad * 2) / (order.length - 1) : 0;
    var x = {};
    order.forEach(function (p, i) { x[p] = pad + step * i; });
    var top = 30, row = 30, H = top + seq.length * row + 16;
    var s = el("svg", { viewBox: "0 0 " + W + " " + H, class: "jf-seq", role: "img" });
    var defs = el("defs", {}, s);
    order.forEach(function (p) {
      var m = el("marker", { id: "jfa-" + p, viewBox: "0 0 10 10", refX: 9, refY: 5, markerWidth: 7, markerHeight: 7, orient: "auto" }, defs);
      el("path", { d: "M0 0L10 5L0 10z", fill: laneVar(p) }, m);
    });
    // lifelines + heads
    order.forEach(function (p) {
      el("line", { x1: x[p], x2: x[p], y1: 24, y2: H - 4, stroke: "var(--vrc-line)", "stroke-dasharray": "3 4" }, s);
      el("rect", { x: x[p] - 46, y: 2, width: 92, height: 20, rx: 5, fill: "var(--vrc-surface2)", stroke: laneVar(p) }, s);
      el("text", { x: x[p], y: 16, "text-anchor": "middle", class: "jf-head", fill: laneVar(p) }, s, laneName(p));
    });
    // messages
    var y = top + 12;
    seq.forEach(function (m) {
      var from = m[0], to = m[1], label = m[2], dashed = m[3];
      var x1 = x[from], x2 = x[to], dir = x2 >= x1 ? 1 : -1;
      el("line", {
        x1: x1 + dir * 4, x2: x2 - dir * 3, y1: y, y2: y,
        stroke: laneVar(from), "stroke-width": 1.5,
        "stroke-dasharray": dashed ? "5 3" : "",
        "marker-end": "url(#jfa-" + from + ")"
      }, s);
      el("text", { x: (x1 + x2) / 2, y: y - 5, "text-anchor": "middle" }, s, label);
      y += row;
    });
    return s;
  }

  function payload(ph) {
    var wrap = h("div", "jf-right");
    if (ph.req) {
      var c = h("div", "jf-card");
      var lbl = h("div", "jf-lbl");
      if (ph.req.op) lbl.appendChild(h("span", "jf-op", ph.req.op));
      lbl.appendChild(document.createTextNode(ph.req.title || "Request"));
      c.appendChild(lbl);
      c.appendChild(h("pre", "jf-pre", ph.req.code));
      wrap.appendChild(c);
    }
    if (ph.res) {
      var rc = h("div", "jf-card");
      rc.appendChild(h("div", "jf-lbl", ph.res.title || "Response"));
      var tabs = ph.res.tabs || [];
      if (tabs.length > 1) {
        var bar = h("div", "jf-stabs");
        var pre = h("pre", "jf-pre", tabs[0].code);
        tabs.forEach(function (t, i) {
          var b = h("button", "jf-stab jf-" + (t.kind || "plain"), t.label);
          b.setAttribute("aria-selected", i === 0 ? "true" : "false");
          b.addEventListener("click", function () {
            bar.querySelectorAll(".jf-stab").forEach(function (x) { x.setAttribute("aria-selected", "false"); });
            b.setAttribute("aria-selected", "true");
            pre.textContent = t.code;
          });
          bar.appendChild(b);
        });
        rc.appendChild(bar);
        rc.appendChild(pre);
      } else if (tabs.length === 1) {
        rc.appendChild(h("pre", "jf-pre", tabs[0].code));
      }
      wrap.appendChild(rc);
    }
    if (ph.gate) {
      var g = h("div", "jf-gate");
      var ok = h("div", "jf-g-ok"); ok.appendChild(h("b", null, ph.gate.ok.code)); ok.appendChild(document.createTextNode(ph.gate.ok.text));
      var bad = h("div", "jf-g-bad"); bad.appendChild(h("b", null, ph.gate.bad.code)); bad.appendChild(document.createTextNode(ph.gate.bad.text));
      g.appendChild(ok); g.appendChild(bad);
      wrap.appendChild(g);
    }
    return wrap;
  }

  function render(root) {
    var data;
    var blob = root.querySelector(".jf-data");
    if (!blob) return;
    try { data = JSON.parse(blob.textContent); } catch (e) { return; }
    var phases = data.phases || [];
    var startId = data.start || (phases[0] && phases[0].id);

    var tabsEl = h("div", "jf-tabs");
    tabsEl.setAttribute("role", "tablist");
    var panel = h("div", "jf-panel");

    function select(id) {
      var ph = phases.filter(function (p) { return p.id === id; })[0];
      if (!ph) return;
      tabsEl.querySelectorAll(".jf-tab").forEach(function (t) {
        t.setAttribute("aria-selected", t.dataset.id === id ? "true" : "false");
        t.setAttribute("tabindex", t.dataset.id === id ? "0" : "-1");
      });
      panel.textContent = "";
      var left = h("div", "jf-card");
      left.appendChild(h("h4", null, ph.id + " · " + ph.name));
      if (ph.desc) left.appendChild(h("p", "jf-desc", ph.desc));
      if (ph.seq) left.appendChild(sequence(ph.seq));
      if (ph.note) left.appendChild(h("div", "jf-note", ph.note));
      panel.appendChild(left);
      panel.appendChild(payload(ph));
    }

    phases.forEach(function (ph) {
      var t = h("div", "jf-tab");
      t.dataset.id = ph.id;
      t.setAttribute("role", "tab");
      t.appendChild(h("b", null, ph.id));
      t.appendChild(document.createTextNode(ph.name));
      if (ph.gate) t.appendChild(h("span", "jf-gatedot"));
      t.addEventListener("click", function () { select(ph.id); });
      t.addEventListener("keydown", function (e) {
        var ids = phases.map(function (p) { return p.id; });
        var i = ids.indexOf(ph.id);
        if (e.key === "ArrowRight" || e.key === "ArrowLeft") {
          e.preventDefault();
          var ni = (i + (e.key === "ArrowRight" ? 1 : ids.length - 1)) % ids.length;
          select(ids[ni]);
          tabsEl.querySelector('.jf-tab[data-id="' + ids[ni] + '"]').focus();
        }
      });
      tabsEl.appendChild(t);
    });

    root.innerHTML = "";
    root.appendChild(tabsEl);
    root.appendChild(panel);
    root.setAttribute("data-ready", "1");
    select(startId);
  }

  function boot() {
    document.querySelectorAll(".joinflow").forEach(render);
  }
  if (document.readyState === "loading") document.addEventListener("DOMContentLoaded", boot);
  else boot();
  // Material instant-navigation: re-render after page swaps
  if (window.document$ && typeof window.document$.subscribe === "function") {
    window.document$.subscribe(boot);
  }
})();

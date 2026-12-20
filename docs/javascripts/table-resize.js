/* Content tables: balanced default column widths + drag-to-resize.
 *
 * Browsers share table width out by each column's unwrapped (max-content)
 * width, so one long URL makes its column take almost everything and squeezes
 * the rest to a few characters. For tables that don't fit, we compute a
 * balanced layout instead: cap each column at ~45% of the available width,
 * then hand any leftover back to the capped columns. Tables that already fit
 * keep the browser's layout.
 *
 * Each header cell (except the last) also gets a drag handle on its right
 * edge. Dragging changes only that column; the table grows or shrinks and
 * scrolls sideways inside Material's wrapper. Double-click a handle to go back
 * to the default layout. */
(function () {
  "use strict";
  var MIN = 56;          // narrowest a column may get, px
  var CAP = 0.45;        // a column's share of the available width before capping

  function headers(table) {
    var row = table.tHead && table.tHead.rows[0];
    return row ? Array.prototype.slice.call(row.cells) : [];
  }

  function widths(ths) {
    return ths.map(function (th) { return th.getBoundingClientRect().width; });
  }

  function apply(table, ths, ws) {
    ths.forEach(function (th, i) { th.style.width = Math.round(ws[i]) + "px"; });
    table.style.width = Math.round(ws.reduce(function (a, b) { return a + b; }, 0)) + "px";
    table.style.maxWidth = "none";
    table.style.tableLayout = "fixed";
  }

  function clear(table, ths) {
    ths.forEach(function (th) { th.style.width = ""; });
    table.style.width = "";
    table.style.maxWidth = "";
    table.style.tableLayout = "";
  }

  // Natural (unwrapped) width of every column.
  function maxContent(table, ths) {
    clear(table, ths);
    table.style.width = "max-content";
    table.style.maxWidth = "none";
    var m = widths(ths);
    clear(table, ths);
    return m;
  }

  function available(table) {
    var host = table.closest(".md-typeset__scrollwrap") || table.parentElement;
    return host ? host.clientWidth : 0;
  }

  // Balanced default layout, or null when the browser's own layout is fine.
  function balanced(table, ths) {
    var avail = available(table) - 2;          // borders
    if (avail <= 0) return null;               // hidden (collapsed details, inactive tab)
    var m = maxContent(table, ths);
    var total = m.reduce(function (a, b) { return a + b; }, 0);
    if (total <= avail) return null;           // fits as-is

    var cap = Math.max(MIN, avail * CAP);
    var w = m.map(function (x) { return Math.max(MIN, Math.min(x, cap)); });
    var sum = w.reduce(function (a, b) { return a + b; }, 0);

    if (sum < avail) {
      // give the spare room to the columns that were capped, by how much they wanted
      var want = m.map(function (x, i) { return Math.max(0, x - w[i]); });
      var wantSum = want.reduce(function (a, b) { return a + b; }, 0);
      if (wantSum > 0) {
        var spare = avail - sum;
        w = w.map(function (x, i) { return x + Math.min(want[i], spare * want[i] / wantSum); });
      }
    } else if (sum > avail) {
      // too many wide columns: scale down, but never below MIN
      var flex = w.map(function (x) { return x - MIN; });
      var flexSum = flex.reduce(function (a, b) { return a + b; }, 0);
      var over = sum - avail;
      if (flexSum > 0) {
        w = w.map(function (x, i) { return x - Math.min(flex[i], over * flex[i] / flexSum); });
      }
    }
    return w;
  }

  function layout(table) {
    if (table.dataset.colsUser) return;        // the reader has resized it; leave it
    var ths = headers(table);
    var w = balanced(table, ths);
    if (w) { apply(table, ths, w); table.dataset.colsDefault = JSON.stringify(w); }
    else { clear(table, ths); delete table.dataset.colsDefault; }
  }

  function setup(table) {
    if (table.dataset.colsResizable) { layout(table); return; }
    var ths = headers(table);
    if (ths.length < 2) return;
    table.dataset.colsResizable = "1";

    ths.slice(0, -1).forEach(function (th) {
      var grip = document.createElement("span");
      grip.className = "col-resizer";
      grip.setAttribute("aria-hidden", "true");
      grip.title = "Drag to resize · double-click to reset";
      th.appendChild(grip);

      grip.addEventListener("pointerdown", function (e) {
        e.preventDefault();
        apply(table, ths, widths(ths));        // freeze the current layout
        table.dataset.colsUser = "1";
        var startX = e.clientX;
        var startW = th.getBoundingClientRect().width;
        var startT = table.getBoundingClientRect().width;
        try { grip.setPointerCapture(e.pointerId); } catch (err) { /* pointer already gone */ }
        table.classList.add("col-resizing");

        function move(ev) {
          var w = Math.max(MIN, startW + (ev.clientX - startX));
          th.style.width = w + "px";
          table.style.width = (startT + (w - startW)) + "px";
        }
        function up() {
          grip.removeEventListener("pointermove", move);
          grip.removeEventListener("pointerup", up);
          grip.removeEventListener("pointercancel", up);
          table.classList.remove("col-resizing");
        }
        grip.addEventListener("pointermove", move);
        grip.addEventListener("pointerup", up);
        grip.addEventListener("pointercancel", up);
      });

      grip.addEventListener("dblclick", function (e) {
        e.preventDefault();
        delete table.dataset.colsUser;
        layout(table);
      });
    });

    layout(table);
  }

  function all() { return document.querySelectorAll(".md-typeset table:not([class])"); }

  function boot() {
    all().forEach(setup);
    // web fonts change text widths; lay out again once they're in
    if (document.fonts && document.fonts.ready) {
      document.fonts.ready.then(function () { all().forEach(layout); });
    }
  }

  var timer;
  window.addEventListener("resize", function () {
    clearTimeout(timer);
    timer = setTimeout(function () { all().forEach(layout); }, 150);
  });
  // tables inside <details> or content tabs are 0-wide until shown
  document.addEventListener("toggle", function () { all().forEach(layout); }, true);
  document.addEventListener("change", function (e) {
    if (e.target && e.target.matches && e.target.matches(".tabbed-set > input")) all().forEach(layout);
  });

  if (document.readyState === "loading") document.addEventListener("DOMContentLoaded", boot);
  else boot();
  if (window.document$ && typeof window.document$.subscribe === "function") {
    window.document$.subscribe(boot);
  }
})();

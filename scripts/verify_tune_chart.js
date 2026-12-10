#!/usr/bin/env node
// Headless verification of the Expert Lock Map Surface. Loads the real
// data/app.js in a vm context with a minimal DOM stub, calls the actual
// drawTuneChart, and asserts the produced SVG is well formed: one facet per
// grid square, every point inside the viewBox, one draggable node per cell,
// PT cells drawn on the floor in grey, and the legend filled. No browser required.
// (The old 2D speed / throttle line chart this used to check is gone from Edge's UI.)
const fs = require("fs");
const path = require("path");
const vm = require("vm");

const src = fs.readFileSync(path.join(__dirname, "..", "data", "app.js"), "utf8");

// --- minimal DOM stub -------------------------------------------------------
function makeNode(id) {
  const handlers = {};
  const children = [];
  return {
    id,
    className: "",
    innerHTML: "",
    textContent: "",
    value: "",
    placeholder: "",
    type: "text",
    disabled: false,
    hidden: false,
    style: {},
    checked: false,
    dataset: {},
    _attrs: {},
    _children: children,
    classList: { add() {}, remove() {}, toggle() {}, contains() { return false; } },
    setAttribute(k, v) { this._attrs[k] = v; },
    getAttribute(k) { return this._attrs[k] ?? null; },
    removeAttribute(k) { delete this._attrs[k]; },
    appendChild(c) { children.push(c); return c; },
    prepend(c) { children.unshift(c); },
    focus() {},
    select() {},
    addEventListener(ev, fn) { (handlers[ev] = handlers[ev] || []).push(fn); },
    _fire(ev) { (handlers[ev] || []).forEach((fn) => fn({})); },
    querySelectorAll() { return []; },
    // chartLayer() looks for ":scope > .chart-svg"
    querySelector(sel) {
      if (sel.includes(".chart-svg")) return children.find((c) => c.className === "chart-svg") || null;
      return null;
    },
  };
}

const nodes = {};
function getNode(id) {
  if (!nodes[id]) nodes[id] = makeNode(id);
  return nodes[id];
}

const documentStub = {
  addEventListener() {},
  getElementById: (id) => getNode(id),
  querySelectorAll: () => [],
  querySelector: () => null,
  createElement: () => makeNode("created"),
  body: makeNode("body"),
};

const ctx = {
  document: documentStub,
  navigator: {}, // app.js checks for a service worker at load (navigator.serviceWorker)
  window: {},
  console,
  setTimeout,
  clearTimeout,
  setInterval: () => 0,
  clearInterval: () => {},
  fetch: () => Promise.reject(new Error("no network in verify")),
  AbortController: function () { this.signal = {}; this.abort = () => {}; },
  Math,
  Number,
  Array,
  JSON,
  parseInt,
  parseFloat,
  isNaN,
};
vm.createContext(ctx);
vm.runInContext(src, ctx);
const run = (code) => vm.runInContext(code, ctx); // top-level let / const are not ctx properties

// --- assertions -------------------------------------------------------------
let failures = 0;
function check(cond, msg) {
  if (!cond) { failures++; console.error("FAIL:", msg); }
  else console.log("ok  :", msg);
}

const host = getNode("tuneChart");
const layerHtml = () => {
  const layer = host._children.find((c) => c.className === "chart-svg");
  return layer ? layer.innerHTML : "";
};

function analyzeSurface(html, rows, cols, label) {
  const vb = html.match(/viewBox="0 0 (\d+) (\d+)"/);
  check(!!vb, `${label}: svg has a viewBox`);
  const W = vb ? Number(vb[1]) : 0, H = vb ? Number(vb[2]) : 0;
  const polys = [...html.matchAll(/<polygon points="([^"]+)"/g)].map((m) => m[1]);
  check(polys.length === (rows - 1) * (cols - 1), `${label}: ${(rows - 1) * (cols - 1)} surface facets (got ${polys.length})`);
  let inBounds = true;
  polys.forEach((p) => p.trim().split(/\s+/).forEach((xy) => {
    const [x, y] = xy.split(",").map(Number);
    if (Number.isNaN(x) || Number.isNaN(y) || x < 0 || x > W || y < 0 || y > H) inBounds = false;
  }));
  check(inBounds, `${label}: every facet corner inside the ${W}x${H} viewBox`);
}

// Default map from the Edge defaults
ctx.initTuneChart();
const rows = run("throttleHeader.length");
const cols = run("speedHeader.length");
analyzeSurface(layerHtml(), rows, cols, "default map");
check(run("tuneNodes.length") === rows * cols, `one draggable node per cell (${rows * cols})`);
check(/linear-gradient/.test(getNode("chartLegend").innerHTML), "legend gradient set");

// PT cell: drawn on the floor and greyed; its kept number is untouched
run("currentPT = blankPT(); currentLock[3][3] = 80; currentPT[3][3] = 1; drawTuneChart();");
check(/rgb\(70,76,84\)/.test(layerHtml()), "PT cell: grey facet / node drawn");
check(run("lockHeight(3, 3)") === 0, "PT cell: drawn at height 0");
check(run("currentLock[3][3]") === 80, "PT cell: kept number stays 80");
check(run("JSON.stringify(normalisePT([[1, 0], null]).slice(0, 2).map((r) => r.slice(0, 2)))") === "[[1,0],[0,0]]",
  "normalisePT: keeps valid flags, blanks bad rows");

// The drawing has its own layer, so a drag overlay appended to the host survives a redraw
host.appendChild({ className: "chart-touch" });
run("drawTuneChart();");
check(host._children.some((c) => c.className === "chart-touch"), "redraw keeps the drag overlay");
check(host._children.filter((c) => c.className === "chart-svg").length === 1, "redraw reuses one chart layer");

// Non-ascending axis while editing: still drawn, still in bounds
run("currentPT = blankPT(); speedHeader = [0, 90, 30, 120, 60, 180, 160]; drawTuneChart();");
analyzeSurface(layerHtml(), rows, cols, "non-ascending speed axis");

console.log(failures === 0 ? "\nALL CHART CHECKS PASSED" : `\n${failures} CHECK(S) FAILED`);
process.exit(failures === 0 ? 0 : 1);

// Kucuk ANSI terminali: SGR renkleri (16/256/24 bit), \r, \b, \t, satir ve ekran silme.
const MAX_LINES = 5000;
const TOKEN = /\x1b\[([0-?]*)[ -/]*([@-~])|\x1b[^[]|[\n\r\b\t]|[^\x1b\n\r\b\t]+/g;
const PARTIAL_ESCAPE = /\x1b(?:\[[0-?]*[ -/]*)?$/;

const PLAIN = Object.freeze({});

function color256(n) {
  if (n < 16) return `var(--ansi-${n})`;
  if (n >= 232) {
    const gray = 8 + (n - 232) * 10;
    return `rgb(${gray} ${gray} ${gray})`;
  }
  const level = (v) => (v ? 55 + v * 40 : 0);
  n -= 16;
  return `rgb(${level(Math.floor(n / 36))} ${level(Math.floor(n / 6) % 6)} ${level(n % 6)})`;
}

function applySgr(style, params) {
  const codes = params.split(/[;:]/).map(Number);
  let next = { ...style };
  for (let i = 0; i < codes.length; i++) {
    const c = codes[i];
    if (c === 0) next = {};
    else if (c === 1) next.bold = true;
    else if (c === 2) next.dim = true;
    else if (c === 3) next.italic = true;
    else if (c === 4) next.underline = true;
    else if (c === 7) next.inverse = true;
    else if (c === 22) next.bold = next.dim = false;
    else if (c === 23) next.italic = false;
    else if (c === 24) next.underline = false;
    else if (c === 27) next.inverse = false;
    else if (c >= 30 && c <= 37) next.fg = color256(c - 30);
    else if (c >= 90 && c <= 97) next.fg = color256(c - 90 + 8);
    else if (c >= 40 && c <= 47) next.bg = color256(c - 40);
    else if (c >= 100 && c <= 107) next.bg = color256(c - 100 + 8);
    else if (c === 39) next.fg = undefined;
    else if (c === 49) next.bg = undefined;
    else if (c === 38 || c === 48) {
      const key = c === 38 ? "fg" : "bg";
      if (codes[i + 1] === 5) {
        next[key] = color256(codes[i + 2]);
        i += 2;
      } else if (codes[i + 1] === 2) {
        next[key] = `rgb(${codes[i + 2]} ${codes[i + 3]} ${codes[i + 4]})`;
        i += 4;
      }
    }
  }
  return next;
}

function createSpan(text, style) {
  const span = document.createElement("span");
  span.textContent = text;
  let { fg, bg } = style;
  if (style.inverse) [fg, bg] = [bg ?? "var(--terminal-bg)", fg ?? "var(--terminal-fg)"];
  if (fg) span.style.color = fg;
  if (bg) span.style.backgroundColor = bg;
  if (style.bold) span.style.fontWeight = "bold";
  if (style.dim) span.style.opacity = "0.7";
  if (style.italic) span.style.fontStyle = "italic";
  if (style.underline) span.style.textDecoration = "underline";
  return span;
}

export class Terminal {
  constructor(element) {
    this.element = element;
    this.buffer = "";
    this.scheduled = false;
    this.style = PLAIN;
    this.clear();
  }

  write(text) {
    this.buffer += text;
    if (this.scheduled) return;
    this.scheduled = true;
    requestAnimationFrame(() => {
      this.scheduled = false;
      this.flush();
    });
  }

  flush() {
    const el = this.element;
    const atBottom = el.scrollHeight - el.scrollTop - el.clientHeight < 40;

    const partial = this.buffer.match(PARTIAL_ESCAPE)?.[0] ?? "";
    const text = this.buffer.slice(0, this.buffer.length - partial.length);
    this.buffer = partial;
    for (const [token, params, final] of text.matchAll(TOKEN)) this.handle(token, params, final);
    this.renderLine();

    while (el.childElementCount > MAX_LINES) el.firstElementChild.remove();
    if (atBottom) el.scrollTop = el.scrollHeight;
  }

  handle(token, params, final) {
    if (final) this.control(params, final);
    else if (token === "\n") this.newLine();
    else if (token === "\r") this.column = 0;
    else if (token === "\b") this.column = Math.max(0, this.column - 1);
    else if (token === "\t") this.put(" ".repeat(8 - (this.column % 8)));
    else if (token[0] !== "\x1b") this.put(token);
  }

  control(params, final) {
    const n = Number.parseInt(params, 10) || 0;
    if (final === "m") this.style = applySgr(this.style, params);
    else if (final === "K") this.eraseLine(n);
    else if (final === "J" && n >= 2) this.clear();
    else if (final === "C") this.column += n || 1;
    else if (final === "D") this.column = Math.max(0, this.column - (n || 1));
    else if (final === "G") this.column = Math.max(0, n - 1);
  }

  put(text) {
    while (this.cells.length < this.column) this.cells.push([" ", PLAIN]);
    for (const char of text) this.cells[this.column++] = [char, this.style];
  }

  eraseLine(mode) {
    if (mode === 0) this.cells.length = Math.min(this.cells.length, this.column);
    else if (mode === 2) this.cells = [];
    else for (let i = 0; i <= this.column && i < this.cells.length; i++) this.cells[i] = [" ", PLAIN];
  }

  newLine() {
    if (this.line) this.renderLine();
    this.cells = [];
    this.column = 0;
    this.line = document.createElement("div");
    this.element.append(this.line);
  }

  clear() {
    this.element.replaceChildren();
    this.line = null;
    this.newLine();
  }

  renderLine() {
    const spans = [];
    for (let i = 0; i < this.cells.length; ) {
      const style = this.cells[i][1];
      let text = "";
      while (i < this.cells.length && this.cells[i][1] === style) text += this.cells[i++][0];
      spans.push(createSpan(text, style));
    }
    this.line.replaceChildren(...spans);
  }
}

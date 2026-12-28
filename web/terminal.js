// Kucuk bir terminal: metin, satir ici imlec hareketi ve ANSI (SGR) renkleri.
const MAX_LINES = 5000;
const PLAIN = Object.freeze({});
const RULE = /^\s*([^\w\s])\1{19,}\s*$/; // ==== veya ---- gibi ayirici satirlar

/** 256 renk paletindeki rengi CSS degerine cevirir. */
function paletteColor(n) {
  if (n < 16) return `var(--ansi-${n})`;
  if (n >= 232) return `rgb(${Array(3).fill(8 + (n - 232) * 10).join()})`;
  const level = (v) => (v ? 55 + v * 40 : 0);
  n -= 16;
  return `rgb(${level(Math.floor(n / 36))},${level(Math.floor(n / 6) % 6)},${level(n % 6)})`;
}

function applySgr(style, params) {
  let next = { ...style };
  for (let i = 0; i < params.length; i++) {
    const p = params[i];
    if (p === 0) next = {};
    else if (p === 1) next.bold = true;
    else if (p === 2) next.dim = true;
    else if (p === 3) next.italic = true;
    else if (p === 4) next.underline = true;
    else if (p === 7) next.inverse = true;
    else if (p === 22) next.bold = next.dim = false;
    else if (p === 23) next.italic = false;
    else if (p === 24) next.underline = false;
    else if (p === 27) next.inverse = false;
    else if (p >= 30 && p <= 37) next.fg = paletteColor(p - 30);
    else if (p >= 90 && p <= 97) next.fg = paletteColor(p - 82);
    else if (p === 39) next.fg = undefined;
    else if (p >= 40 && p <= 47) next.bg = paletteColor(p - 40);
    else if (p >= 100 && p <= 107) next.bg = paletteColor(p - 92);
    else if (p === 49) next.bg = undefined;
    else if (p === 38 || p === 48) {
      const key = p === 38 ? "fg" : "bg";
      if (params[i + 1] === 5) {
        next[key] = paletteColor(params[i + 2] ?? 0);
        i += 2;
      } else if (params[i + 1] === 2) {
        next[key] = `rgb(${params.slice(i + 2, i + 5).join()})`;
        i += 4;
      }
    }
  }
  return next;
}

function renderRun(text, style) {
  if (style === PLAIN) return document.createTextNode(text);
  const span = document.createElement("span");
  span.textContent = text;
  let { fg, bg } = style;
  if (style.inverse) [fg, bg] = [bg ?? "var(--bg)", fg ?? "var(--fg)"];
  if (fg) span.style.color = fg;
  if (bg) span.style.backgroundColor = bg;
  if (style.bold) span.style.fontWeight = "700";
  if (style.dim) span.style.opacity = "0.7";
  if (style.italic) span.style.fontStyle = "italic";
  if (style.underline) span.style.textDecoration = "underline";
  return span;
}

export class Terminal {
  #element;
  #line; // etkin satirin DOM ogesi
  #cells = []; // etkin satir: { char, style }
  #column = 0;
  #style = PLAIN;
  #escape = ""; // parcalar arasinda bolunmus kacis dizisi
  #queue = "";
  #scheduled = false;

  constructor(element) {
    this.#element = element;
    this.clear();
  }

  clear() {
    this.#element.replaceChildren();
    this.#cells = [];
    this.#column = 0;
    this.#addLine();
  }

  /** Tamponsuz stdout cok sayida kucuk parca uretir; hepsini birlikte ciz. */
  write(text) {
    this.#queue += text;
    if (this.#scheduled) return;
    this.#scheduled = true;
    setTimeout(() => this.#flush(), 0);
  }

  scrollToEnd() {
    this.#element.scrollTop = this.#element.scrollHeight;
  }

  #flush() {
    const { scrollHeight, scrollTop, clientHeight } = this.#element;
    const following = scrollHeight - scrollTop - clientHeight < 40;
    const text = this.#queue;
    this.#queue = "";
    this.#scheduled = false;
    for (const char of text) this.#put(char);
    this.#render();
    while (this.#element.childElementCount > MAX_LINES) this.#element.firstElementChild.remove();
    if (following) this.scrollToEnd();
  }

  #put(char) {
    if (this.#escape) return this.#continueEscape(char);
    if (char === "\x1b") this.#escape = char;
    else if (char === "\n") {
      this.#render();
      this.#cells = [];
      this.#column = 0;
      this.#addLine();
    } else if (char === "\r") this.#column = 0;
    else if (char === "\b") this.#column = Math.max(0, this.#column - 1);
    else if (char === "\t") {
      do this.#print(" "); while (this.#column % 8);
    } else if (char >= " " && char !== "\x7f") this.#print(char);
  }

  #print(char) {
    while (this.#cells.length < this.#column) this.#cells.push({ char: " ", style: PLAIN });
    this.#cells[this.#column++] = { char, style: this.#style };
  }

  #continueEscape(char) {
    this.#escape += char;
    const sequence = this.#escape;
    if (sequence[1] === "]") { // OSC: BEL veya ESC \ ile biter
      if (char === "\x07" || sequence.endsWith("\x1b\\")) this.#escape = "";
    } else if (sequence[1] !== "[") {
      this.#escape = "";
    } else if (sequence.length > 2 && char >= "@" && char <= "~") {
      this.#escape = "";
      this.#control(char, sequence.slice(2, -1).split(/[;:]/).map(Number));
    }
  }

  #control(command, params) {
    const count = params[0] || 1;
    if (command === "m") {
      const style = applySgr(this.#style, params);
      this.#style = Object.values(style).some(Boolean) ? style : PLAIN;
    } else if (command === "C") this.#column += count;
    else if (command === "D") this.#column = Math.max(0, this.#column - count);
    else if (command === "G") this.#column = count - 1;
    else if (command === "J" && params[0] >= 2) this.clear();
    else if (command === "K") {
      if (params[0] === 0) this.#cells.length = Math.min(this.#cells.length, this.#column);
      else if (params[0] === 2) this.#cells = [];
      else for (let i = 0; i <= this.#column && i < this.#cells.length; i++) {
        this.#cells[i] = { char: " ", style: PLAIN };
      }
    }
  }

  #addLine() {
    this.#line = document.createElement("div");
    this.#element.append(this.#line);
  }

  #render() {
    const nodes = [];
    let text = "";
    this.#cells.forEach(({ char, style }, i) => {
      text += char;
      if (this.#cells[i + 1]?.style !== style) {
        nodes.push(renderRun(text, style));
        text = "";
      }
    });
    this.#line.replaceChildren(...nodes);
    this.#line.classList.toggle("rule", RULE.test(this.#line.textContent));
  }
}

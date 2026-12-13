// Émulation minimale de la bibliothèque UTFT (écran ITDB32S 320 × 240) sur un canvas.
// Les coordonnées sont celles du script Arduino : pixels entiers, coin haut gauche, bornes incluses.

export const SCREEN_W = 320;
export const SCREEN_H = 240;
export const CENTER = -1;

export type Police = 'small' | 'big' | 'seven';
export type RGB = readonly [number, number, number];

// Couleurs UTFT
export const VGA_WHITE: RGB = [255, 255, 255];
export const VGA_SILVER: RGB = [192, 192, 192];
export const VGA_RED: RGB = [255, 0, 0];
export const VGA_GREEN: RGB = [0, 128, 0];
export const VGA_LIME: RGB = [0, 255, 0];
export const VGA_BLUE: RGB = [0, 0, 255];
export const ORANGE: RGB = [255, 140, 0];
export const NOIR: RGB = [0, 0, 0];

// Taille des cellules des polices UTFT (chasse fixe)
const TAILLES: Record<Police, [number, number]> = { small: [8, 12], big: [16, 16], seven: [32, 50] };

// --------------------------------------------------------------------------
// SevenSegNumFont : chiffres 0 à 9, cellule 32 × 50, générés en segments biseautés
// --------------------------------------------------------------------------
const SEGMENTS: Record<number, string> = {
  0: 'abcdef', 1: 'bc', 2: 'abged', 3: 'abgcd', 4: 'fgbc',
  5: 'afgcd', 6: 'afgedc', 7: 'abc', 8: 'abcdefg', 9: 'abcdfg',
};

function genererChiffre(n: number): Uint8Array {
  const W = 32, H = 50, demi = 3;          // épaisseur de segment : 7 px
  const xg = 6, xd = 25, yh = 5, ym = 24.5, yb = 44;   // axes des segments
  const bmp = new Uint8Array(W * H);
  const horiz = (px: number, py: number, yc: number) => {
    const dy = Math.abs(py - yc);
    return dy <= demi && px >= xg + 1.5 + dy && px <= xd - 1.5 - dy;
  };
  const vert = (px: number, py: number, xc: number, y0: number, y1: number) => {
    const dx = Math.abs(px - xc);
    return dx <= demi && py >= y0 + 1.5 + dx && py <= y1 - 1.5 - dx;
  };
  const segs = SEGMENTS[n];
  for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) {
    const px = x + 0.5, py = y + 0.5;
    let on = false;
    for (const s of segs) {
      if (s === 'a') on ||= horiz(px, py, yh);
      else if (s === 'g') on ||= horiz(px, py, ym);
      else if (s === 'd') on ||= horiz(px, py, yb);
      else if (s === 'f') on ||= vert(px, py, xg, yh, ym);
      else if (s === 'b') on ||= vert(px, py, xd, yh, ym);
      else if (s === 'e') on ||= vert(px, py, xg, ym, yb);
      else if (s === 'c') on ||= vert(px, py, xd, ym, yb);
    }
    bmp[y * W + x] = on ? 1 : 0;
  }
  return bmp;
}

export const SEVEN_W = 32;
export const SEVEN_H = 50;
export const GLYPHES_7SEG: Uint8Array[] = Array.from({ length: 10 }, (_, i) => genererChiffre(i));

export function pixel7Seg(chiffre: number, row: number, col: number): boolean {
  return GLYPHES_7SEG[chiffre][row * SEVEN_W + col] === 1;
}

// --------------------------------------------------------------------------
// Contexte de dessin façon UTFT
// --------------------------------------------------------------------------
export class Glcd {
  private couleur = 'rgb(255,255,255)';
  private fond = 'rgb(0,0,0)';
  private police: Police = 'small';

  constructor(private readonly g: CanvasRenderingContext2D) {}

  get ctx(): CanvasRenderingContext2D { return this.g; }

  setColor(c: RGB): void { this.couleur = `rgb(${c[0]},${c[1]},${c[2]})`; }
  setBackColor(c: RGB): void { this.fond = `rgb(${c[0]},${c[1]},${c[2]})`; }
  setFont(p: Police): void { this.police = p; }
  getFontXsize(): number { return TAILLES[this.police][0]; }
  getFontYsize(): number { return TAILLES[this.police][1]; }

  clrScr(): void {
    this.g.fillStyle = '#000';
    this.g.fillRect(0, 0, SCREEN_W, SCREEN_H);
  }

  private rect(x: number, y: number, w: number, h: number, style = this.couleur): void {
    this.g.fillStyle = style;
    this.g.fillRect(x, y, w, h);
  }

  fillRect(x1: number, y1: number, x2: number, y2: number): void {
    const xa = Math.min(x1, x2), ya = Math.min(y1, y2);
    this.rect(xa, ya, Math.abs(x2 - x1) + 1, Math.abs(y2 - y1) + 1);
  }

  drawRect(x1: number, y1: number, x2: number, y2: number): void {
    this.drawLine(x1, y1, x2, y1);
    this.drawLine(x1, y2, x2, y2);
    this.drawLine(x1, y1, x1, y2);
    this.drawLine(x2, y1, x2, y2);
  }

  drawPixel(x: number, y: number): void { this.rect(x, y, 1, 1); }

  drawHLine(x: number, y: number, l: number): void {
    if (l < 0) { l = -l; x -= l; }
    this.rect(x, y, l + 1, 1);
  }

  // Bresenham, pixel par pixel (rendu identique à un TFT)
  drawLine(x1: number, y1: number, x2: number, y2: number): void {
    x1 = Math.trunc(x1); y1 = Math.trunc(y1); x2 = Math.trunc(x2); y2 = Math.trunc(y2);
    if (y1 === y2) { this.rect(Math.min(x1, x2), y1, Math.abs(x2 - x1) + 1, 1); return; }
    if (x1 === x2) { this.rect(x1, Math.min(y1, y2), 1, Math.abs(y2 - y1) + 1); return; }
    this.g.fillStyle = this.couleur;
    const dx = Math.abs(x2 - x1), dy = -Math.abs(y2 - y1);
    const sx = x1 < x2 ? 1 : -1, sy = y1 < y2 ? 1 : -1;
    let err = dx + dy, x = x1, y = y1;
    for (;;) {
      this.g.fillRect(x, y, 1, 1);
      if (x === x2 && y === y2) break;
      const e2 = 2 * err;
      if (e2 >= dy) { err += dy; x += sx; }
      if (e2 <= dx) { err += dx; y += sy; }
    }
  }

  // Algorithmes de UTFT (drawCircle : point milieu ; fillCircle : lignes horizontales)
  drawCircle(x: number, y: number, r: number): void {
    let f = 1 - r, ddx = 1, ddy = -2 * r, x1 = 0, y1 = r;
    const p = (a: number, b: number) => this.rect(a, b, 1, 1);
    p(x, y + r); p(x, y - r); p(x + r, y); p(x - r, y);
    while (x1 < y1) {
      if (f >= 0) { y1--; ddy += 2; f += ddy; }
      x1++; ddx += 2; f += ddx;
      p(x + x1, y + y1); p(x - x1, y + y1); p(x + x1, y - y1); p(x - x1, y - y1);
      p(x + y1, y + x1); p(x - y1, y + x1); p(x + y1, y - x1); p(x - y1, y - x1);
    }
  }

  fillCircle(x: number, y: number, r: number): void {
    for (let y1 = -r; y1 <= 0; y1++) {
      for (let x1 = -r; x1 <= 0; x1++) {
        if (x1 * x1 + y1 * y1 <= r * r) {
          this.drawHLine(x + x1, y + y1, 2 * -x1);
          this.drawHLine(x + x1, y - y1, 2 * -x1);
          break;
        }
      }
    }
  }

  // print : chaque caractère remplit sa cellule avec la couleur de fond (comme UTFT)
  print(s: string, x: number, y: number): void {
    const [cw, ch] = TAILLES[this.police];
    if (x === CENTER) x = Math.trunc((SCREEN_W - s.length * cw) / 2);
    const g = this.g;
    [...s].forEach((c, i) => {
      const cx = x + i * cw;
      this.rect(cx, y, cw, ch, this.fond);
      if (this.police === 'seven') {
        const n = c.charCodeAt(0) - 48;
        if (n >= 0 && n <= 9) this.glyphe7(n, cx, y, 1);
        return;
      }
      if (c === ' ') return;
      g.fillStyle = this.couleur;
      g.textBaseline = 'top';
      g.textAlign = 'center';
      g.font = this.police === 'big' ? 'bold 17px monospace' : 'bold 12px monospace';
      g.fillText(c, cx + cw / 2, y + (this.police === 'big' ? 0 : 0.5), cw);
    });
  }

  // Glyphe 7 segments, agrandi par répétition de pixels
  glyphe7(n: number, x: number, y: number, scale: number): void {
    this.g.fillStyle = this.couleur;
    for (let row = 0; row < SEVEN_H; row++) {
      let debut = -1;
      for (let col = 0; col <= SEVEN_W; col++) {
        const on = col < SEVEN_W && pixel7Seg(n, row, col);
        if (on && debut < 0) debut = col;
        if (!on && debut >= 0) {
          this.g.fillRect(x + debut * scale, y + row * scale, (col - debut) * scale, scale);
          debut = -1;
        }
      }
    }
  }

  drawImage(img: CanvasImageSource, x: number, y: number, w: number, h: number): void {
    const g = this.g;
    g.imageSmoothingEnabled = true;
    g.imageSmoothingQuality = 'high';
    g.drawImage(img, x, y, w, h);
    g.imageSmoothingEnabled = false;
  }
}

// map() d'Arduino : arithmétique entière, troncature
export function arduinoMap(x: number, inMin: number, inMax: number, outMin: number, outMax: number): number {
  return Math.trunc(((x - inMin) * (outMax - outMin)) / (inMax - inMin)) + outMin;
}

export function mapFloatToInt(v: number, inMin: number, inMax: number, outMin: number, outMax: number): number {
  if (inMax === inMin) return outMax;
  let ratio = (v - inMin) / (inMax - inMin);
  if (ratio < 0) ratio = 0;
  if (ratio > 1) ratio = 1;
  return outMin + Math.trunc((outMax - outMin) * ratio + 0.5);
}

export const pad2 = (n: number): string => String(n).padStart(2, '0');

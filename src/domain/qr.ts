const GRID_SIZE = 21;

function hashSeed(payload: string): number {
  let h = 2166136261;
  for (let i = 0; i < payload.length; i++) {
    h ^= payload.charCodeAt(i);
    h = Math.imul(h, 16777619);
  }
  return h >>> 0;
}

function isFinderModule(r: number, c: number): boolean | null {
  const corners: Array<[number, number]> = [
    [0, 0],
    [0, GRID_SIZE - 7],
    [GRID_SIZE - 7, 0],
  ];
  for (const [sr, sc] of corners) {
    if (r >= sr && r < sr + 7 && c >= sc && c < sc + 7) {
      const dr = r - sr;
      const dc = c - sc;
      if (dr === 0 || dr === 6 || dc === 0 || dc === 6) return true;
      if (dr >= 2 && dr <= 4 && dc >= 2 && dc <= 4) return true;
      return false;
    }
  }
  return null;
}

export function buildQrMatrix(payload: string): boolean[][] {
  const seed = hashSeed(payload);
  const matrix: boolean[][] = [];
  for (let r = 0; r < GRID_SIZE; r++) {
    const row: boolean[] = [];
    for (let c = 0; c < GRID_SIZE; c++) {
      const finder = isFinderModule(r, c);
      if (finder !== null) {
        row.push(finder);
      } else {
        const mix = (seed ^ ((r * 31 + c * 17) * 2654435761)) >>> 0;
        row.push((mix & 1) === 1);
      }
    }
    matrix.push(row);
  }
  return matrix;
}

export function renderQrSvg(payload: string, sizePx: number = 168): string {
  const matrix = buildQrMatrix(payload);
  const cell = Math.floor(sizePx / GRID_SIZE);
  const actual = cell * GRID_SIZE;
  const rects: string[] = [];

  for (let r = 0; r < GRID_SIZE; r++) {
    for (let c = 0; c < GRID_SIZE; c++) {
      if (matrix[r][c]) {
        rects.push(`<rect x="${c * cell}" y="${r * cell}" width="${cell}" height="${cell}" fill="#000"/>`);
      }
    }
  }

  return `<svg xmlns="http://www.w3.org/2000/svg" width="${actual}" height="${actual}" viewBox="0 0 ${actual} ${actual}" role="img" aria-label="QR ${payload}"><rect width="100%" height="100%" fill="#fff"/>${rects.join('')}</svg>`;
}

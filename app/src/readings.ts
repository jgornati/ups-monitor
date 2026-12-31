export type Level = 'Normal' | 'Aviso' | 'Critico';
export type Point = [time: number, celsius: number];
type Hex = `#${string}`;
export type Readings = { points: Point[]; level: Level };

const WINDOW_MS = 6 * 60 * 60 * 1000;
// La placa sube un dato cada 5 minutos: con 3 perdidos algo anda mal.
const STALE_MS = 16 * 60 * 1000;
const GAP_MS = 12 * 60 * 1000;
const MIN_SPAN_C = 2;

export const STALE_COLOR: Hex = '#94a3b8';
const COLORS: Record<Level, Hex> = {
  Normal: '#4ade80',
  Aviso: '#fb923c',
  Critico: '#f87171',
};

export function isValidLink(link: string): boolean {
  return /^https:\/\/script\.google\.com\/\S+\/exec\?key=\S+$/.test(link);
}

export function parseReadings(value: any): Readings {
  if (value?.error) throw new Error(value.error);
  if (!Array.isArray(value?.points)) throw new Error('respuesta inesperada');
  if (value.points.length === 0) throw new Error('la planilla está vacía');
  return { points: value.points, level: value.level in COLORS ? value.level : 'Normal' };
}

export async function fetchReadings(link: string): Promise<Readings> {
  const controller = new AbortController();
  const timer = setTimeout(() => controller.abort(), 20000);
  try {
    const response = await fetch(link, { signal: controller.signal });
    const body = await response.text();
    let value: unknown;
    try {
      value = JSON.parse(body);
    } catch {
      // Google contesta una pagina HTML si el script no es publico o fallo.
      throw new Error('la planilla no respondió bien; revisá el enlace');
    }
    return parseReadings(value);
  } finally {
    clearTimeout(timer);
  }
}

export function summarize({ points, level }: Readings, now = Date.now()) {
  const [time, celsius] = points[points.length - 1];
  const recent = points.filter((point) => point[0] > time - WINDOW_MS);
  const values = recent.map((point) => point[1]);
  const stale = now - time > STALE_MS;
  return {
    celsius: celsius.toFixed(1),
    min: Math.min(...values).toFixed(1),
    max: Math.max(...values).toFixed(1),
    clock: formatClock(time, now),
    stale,
    color: stale ? STALE_COLOR : COLORS[level],
  };
}

function formatClock(time: number, now: number): string {
  const date = new Date(time);
  const pad = (value: number) => String(value).padStart(2, '0');
  const clock = `${pad(date.getHours())}:${pad(date.getMinutes())}`;
  const sameDay = date.toDateString() === new Date(now).toDateString();
  return sameDay ? clock : `${date.getDate()}/${date.getMonth() + 1} ${clock}`;
}

// El mismo SVG sirve para la app y para el widget.
export function chartSvg(points: Point[], width: number, height: number, color: string): string {
  const end = points[points.length - 1][0];
  const recent = points.filter((point) => point[0] > end - WINDOW_MS);
  const values = recent.map((point) => point[1]);
  const middle = (Math.min(...values) + Math.max(...values)) / 2;
  const span = Math.max(Math.max(...values) - Math.min(...values), MIN_SPAN_C) * 1.15;
  const x = (time: number) => (width - 6) * (1 - (end - time) / WINDOW_MS);
  const y = (celsius: number) => height * (0.5 - (celsius - middle) / span);

  let path = '';
  recent.forEach(([time, celsius], index) => {
    const joined = index > 0 && time - recent[index - 1][0] <= GAP_MS;
    path += `${joined ? 'L' : 'M'}${x(time).toFixed(1)} ${y(celsius).toFixed(1)}`;
  });
  const last = values[values.length - 1];
  return (
    `<svg xmlns="http://www.w3.org/2000/svg" width="${width}" height="${height}" viewBox="0 0 ${width} ${height}">` +
    `<path d="${path}" fill="none" stroke="${color}" stroke-width="2.5" stroke-linejoin="round" stroke-linecap="round"/>` +
    `<circle cx="${x(end).toFixed(1)}" cy="${y(last).toFixed(1)}" r="4" fill="${color}"/>` +
    `</svg>`
  );
}

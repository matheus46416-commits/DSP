// Poses procedurais do Crash. Módulo puro (sem dependências), assim pode ser
// testado no Node e reutilizado pelo renderer.
//
// Convenção (espaço do modelo, Euler 'XYZ' = Rx·Ry·Rz):
//  - O modelo olha para +Z, Y é "para cima", +X é o lado esquerdo do Crash.
//  - thigh/arm .x  : negativo = perna/braço para a FRENTE, positivo = para trás.
//  - shin .x       : positivo = joelho dobrando (pé vai para trás).
//  - armL .z       : -1.25 = braço pendurado, 0 = T-pose, +1.35 = braço para cima
//                    (armR é o espelho: sinais invertidos).
//  - torso/head .x : positivo = inclina/olha para frente/baixo.

export const BONE_NAMES = [
  'root', 'torso', 'head',
  'armL', 'foreL', 'handL', 'armR', 'foreR', 'handR',
  'thighL', 'shinL', 'footL', 'thighR', 'shinR', 'footR',
];

export const HANG = 1.25;     // ângulo do braço pendurado
export const LEG = 22;        // comprimento da perna (unidades do modelo)

const sin = Math.sin, cos = Math.cos, abs = Math.abs, max = Math.max;
const clamp = (v, a, b) => Math.min(b, Math.max(a, v));

function base() {
  const b = {};
  for (const n of BONE_NAMES) b[n] = [0, 0, 0];
  b.armL = [0, 0, -HANG];  b.armR = [0, 0, HANG];
  b.foreL = [-0.2, 0, -0.1]; b.foreR = [-0.2, 0, 0.1];
  return b;
}

// Eleva um braço (side 'L' | 'R') para cima com intensidade k (0 = pendurado, 1 = para cima)
function raise(b, side, k, x = 0) {
  const s = side === 'L' ? 1 : -1;
  b['arm' + side] = [x, 0, s * (-HANG + k * (HANG + 1.35))];
}

// Marcha / corrida. ph = fase em radianos.
function gait(out, ph, amp, armAmp, lean, fore) {
  const b = out.b;
  for (const [side, off] of [['L', 0], ['R', Math.PI]]) {
    const p = ph + off, s = sin(p), c = cos(p);
    const a = -amp * s;                              // coxa
    const sh = 0.12 + amp * 1.45 * max(0, c);        // joelho (dobra na fase de balanço)
    b['thigh' + side] = [a, 0, 0];
    b['shin' + side] = [sh, 0, 0];
    b['foot' + side] = [clamp(-(a + sh) * 0.75, -1, 0.5), 0, 0];
  }
  // braços opostos às pernas
  b.armL[0] = armAmp * sin(ph);
  b.armR[0] = -armAmp * sin(ph);
  b.foreL[0] = -fore - 0.25 * max(0, -sin(ph)) ;
  b.foreR[0] = -fore - 0.25 * max(0, sin(ph));
  b.torso = [lean, 0.14 * sin(ph) * (amp / 0.55), 0.03 * cos(ph)];
  b.head = [-lean * 0.6, -0.1 * sin(ph), 0];
  // o corpo desce quando as pernas se afastam (pés tocam o chão)
  const bobAmp = (LEG / 2) * (1 - cos(amp));
  out.bob = -bobAmp * (1 - cos(2 * ph));
}

/**
 * Calcula a pose alvo.
 * @param {string} name  idle|gait|sit|sleep|wave|spin|dizzy|stretch|land|jump|fall|held
 * @param {number} t     tempo (s) dentro do estado / relógio global
 * @param {object} o     parâmetros: ph, amp, armAmp, lean, fore, u (0..1), swing, vy
 * @returns {{b:Object<string,number[]>, bob:number, roll:number, look:number}}
 *          look = quanto a cabeça segue o cursor (0..1)
 */
export function pose(name, t, o = {}) {
  const out = { b: base(), bob: 0, roll: 0, look: 1 };
  const b = out.b;
  switch (name) {
    case 'idle': {
      const br = sin(t * 2.2);
      b.armL[0] = 0.05 * sin(t * 1.1);  b.armR[0] = -0.05 * sin(t * 1.1);
      b.armL[2] += 0.03 * br;           b.armR[2] -= 0.03 * br;
      b.torso = [0.02 * br, 0.05 * sin(t * 0.6), 0.02 * sin(t * 0.7)];
      b.head = [0.02 * sin(t * 1.3), 0.06 * sin(t * 0.8), 0];
      b.root = [0, 0, 0.02 * sin(t * 0.7)];
      out.bob = 0.25 * br;
      break;
    }
    case 'gait': {
      gait(out, o.ph || 0, o.amp ?? 0.55, o.armAmp ?? 0.45, o.lean ?? 0.04, o.fore ?? 0.35);
      out.look = 0.5;
      break;
    }
    case 'sit':
    case 'sleep': {
      const br = sin(t * (name === 'sleep' ? 1.3 : 2.0));
      b.thighL = [-1.45, 0, 0]; b.thighR = [-1.45, 0, 0];
      b.shinL = [0.12, 0, 0];   b.shinR = [0.12, 0, 0];
      b.footL = [0.25, 0, 0];   b.footR = [0.25, 0, 0];
      b.armL = [-0.55, 0, -1.0]; b.armR = [-0.55, 0, 1.0];
      b.foreL = [-0.55, 0, -0.1]; b.foreR = [-0.55, 0, 0.1];
      out.bob = -15.5 + 0.2 * br;
      if (name === 'sleep') {
        b.torso = [0.32 + 0.03 * br, 0, 0.02 * sin(t * 0.5)];
        b.head = [0.55 + 0.05 * br, 0, 0.1];
        out.look = 0;
      } else {
        b.torso = [-0.1 + 0.02 * br, 0.04 * sin(t * 0.6), 0];
        b.head = [0.03 * sin(t), 0.05 * sin(t * 0.7), 0];
      }
      break;
    }
    case 'wave': {
      raise(b, 'L', 1);
      b.foreL = [0, 0, 0.6 * sin(t * 10)];
      b.armL[0] = -0.1;
      b.torso = [0, -0.05, -0.05];
      b.head = [0, 0, 0.05 * sin(t * 10)];
      out.bob = 0.2 * sin(t * 5);
      break;
    }
    case 'spin': {
      // Crash girando: braços abertos na horizontal
      b.armL = [0, 0, -0.12]; b.armR = [0, 0, 0.12];
      b.foreL = [0, 0, 0]; b.foreR = [0, 0, 0];
      b.thighL = [-0.35, 0, 0]; b.thighR = [0.28, 0, 0];
      b.shinL = [0.3, 0, 0];    b.shinR = [0.45, 0, 0];
      b.torso = [0.15, 0, 0];
      b.head = [0, 0, 0];
      out.bob = 1.2;
      out.look = 0;
      break;
    }
    case 'dizzy': {
      const s6 = sin(t * 6), s9 = sin(t * 9);
      b.armL = [0.2 * s6, 0, -0.9 + 0.2 * s9]; b.armR = [-0.2 * s6, 0, 0.9 - 0.2 * s9];
      b.torso = [0.1, 0.0, 0.28 * s6];
      b.head = [0.25 + 0.15 * cos(t * 9), 0.55 * s9, 0.2 * cos(t * 6)];
      b.thighL = [0, 0, 0.1 * s6]; b.thighR = [0, 0, 0.1 * s6];
      b.shinL = [0.1, 0, 0]; b.shinR = [0.1, 0, 0];
      out.roll = 0.08 * s6;
      out.look = 0;
      break;
    }
    case 'stretch': {
      const e = sin(clamp(o.u ?? 0, 0, 1) * Math.PI);
      raise(b, 'L', e); raise(b, 'R', e);
      b.foreL = [-0.1, 0, 0]; b.foreR = [-0.1, 0, 0];
      b.torso = [-0.3 * e, 0, 0];
      b.head = [-0.35 * e, 0, 0];
      out.bob = 0.5 * e;
      break;
    }
    case 'land': {
      b.thighL = [-0.9, 0, 0]; b.thighR = [-0.9, 0, 0];
      b.shinL = [1.4, 0, 0];   b.shinR = [1.4, 0, 0];
      b.footL = [-0.5, 0, 0];  b.footR = [-0.5, 0, 0];
      b.torso = [0.32, 0, 0];
      b.head = [-0.2, 0, 0];
      b.armL = [-0.6, 0, -1.0]; b.armR = [-0.6, 0, 1.0];
      out.bob = -8;
      break;
    }
    case 'jump': {
      // comemoração no ar: braços pra cima, pernas encolhidas
      raise(b, 'L', 0.95); raise(b, 'R', 0.95);
      b.foreL = [0, 0, 0.15]; b.foreR = [0, 0, -0.15];
      b.thighL = [-0.75, 0, 0]; b.thighR = [-0.35, 0, 0];
      b.shinL = [1.1, 0, 0];   b.shinR = [0.7, 0, 0];
      b.footL = [-0.3, 0, 0];  b.footR = [-0.2, 0, 0];
      b.torso = [0.08, 0, 0];
      b.head = [-0.15, 0, 0];
      break;
    }
    case 'fall': {
      const f = sin(t * 18), g = cos(t * 18);
      raise(b, 'L', 0.95 + 0.1 * f); raise(b, 'R', 0.95 + 0.1 * g);
      b.foreL = [0, 0, 0.3 * f]; b.foreR = [0, 0, -0.3 * g];
      b.thighL = [-0.35 + 0.35 * f, 0, 0]; b.thighR = [-0.35 + 0.35 * g, 0, 0];
      b.shinL = [0.5, 0, 0]; b.shinR = [0.5, 0, 0];
      b.torso = [0, 0, 0.1 * f];
      b.head = [-0.25, 0, 0];
      out.look = 0;
      break;
    }
    case 'held': {
      // pendurado pelo mouse: braços pra cima, pernas balançando
      const sw = o.swing || 0;
      const w = sin(t * 5);
      raise(b, 'L', 0.9 + 0.05 * w); raise(b, 'R', 0.9 - 0.05 * w);
      b.foreL = [0, 0, 0.1]; b.foreR = [0, 0, -0.1];
      b.thighL = [0.05 + 0.3 * w + sw * 0.4, 0, 0]; b.thighR = [0.05 - 0.3 * w + sw * 0.4, 0, 0];
      b.shinL = [0.35 + 0.25 * max(0, -w), 0, 0]; b.shinR = [0.35 + 0.25 * max(0, w), 0, 0];
      b.footL = [0.3, 0, 0]; b.footR = [0.3, 0, 0];
      b.torso = [0, 0, 0.05 * sin(t * 3)];
      b.head = [0.2, 0, 0];
      out.look = 0.3;
      break;
    }
    default:
      break;
  }
  return out;
}

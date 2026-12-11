/* Gaffer — people: personalities, faces, kits and crests. All drawn in code, all made up. */
(function (root) {
  'use strict';
  const E = root.Engine || require('./world.js');

  // Small seeded random so a player's look never changes between visits.
  function seeded(seed) {
    let a = (seed * 2654435761) >>> 0;
    return function () {
      a = (a + 0x6d2b79f5) >>> 0;
      let t = a;
      t = Math.imul(t ^ (t >>> 15), t | 1);
      t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
      return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
    };
  }
  const sPick = (r, arr) => arr[Math.floor(r() * arr.length)];
  const sInt = (r, a, b) => a + Math.floor(r() * (b - a + 1));

  const SKIN = ['#f6d7c3', '#eac0a0', '#d9a37f', '#b97d56', '#8d5a3b', '#5e3b26'];
  const HAIR_COL = ['#1b1410', '#3b2417', '#6a4325', '#a8763e', '#d8b56a', '#8a8a8a', '#b5462a'];
  const HAIR = ['short', 'buzz', 'curly', 'long', 'bald', 'quiff', 'afro'];

  function makeTraits(id) {
    const r = seeded(id * 7 + 3);
    const t = () => sInt(r, 1, 20);
    return { ambition: t(), loyalty: t(), temper: t(), pro: t(), pressure: t() };
  }
  // Skin tone weights per name pool (index into SKIN), so squads look like real squads.
  const SKIN_W = { ie: [5, 5, 2, 1, 1, 1], en: [4, 4, 2, 1, 2, 2], de: [4, 4, 2, 1, 1, 1], fr: [3, 3, 2, 2, 3, 3], es: [2, 4, 4, 1, 1, 1], it: [2, 4, 4, 1, 1, 1], world: [1, 1, 2, 2, 3, 3] };
  function makeLook(id, nat) {
    const r = seeded(id * 13 + 11);
    const w = SKIN_W[nat] || SKIN_W.world;
    let x = r() * w.reduce((a, b) => a + b, 0), si = 0;
    while (x > w[si]) { x -= w[si]; si++; }
    const skin = SKIN[Math.min(si, SKIN.length - 1)];
    const dark = SKIN.indexOf(skin) >= 4;
    return {
      skin,
      hair: sPick(r, dark ? ['buzz', 'short', 'curly', 'afro', 'bald', 'short'] : HAIR),
      hairCol: dark ? sPick(r, HAIR_COL.slice(0, 2)) : sPick(r, HAIR_COL),
      beard: sInt(r, 0, 3),
      brow: sInt(r, 0, 2),
      eyes: sPick(r, ['#3a2a1c', '#2c4a6b', '#3f5a32', '#1d1d1d'])
    };
  }

  const PATTERNS = ['plain', 'stripes', 'hoops', 'sash', 'halves', 'pinstripe'];
  function contrast(hex) {
    const [r, g, b] = rgb(hex);
    return (r * 299 + g * 587 + b * 114) / 1000 > 140 ? '#111111' : '#ffffff';
  }
  function rgb(hex) {
    const h = hex.replace('#', '');
    return [0, 2, 4].map((i) => parseInt(h.slice(i, i + 2), 16));
  }
  function makeKit(club) {
    const r = seeded(club.id * 31 + 5);
    const c1 = club.colour;
    const c2 = sPick(r, ['#ffffff', '#ffffff', '#111111', contrast(c1), '#f2c230']);
    return {
      home: { pattern: sPick(r, PATTERNS), c1, c2 },
      away: { pattern: sPick(r, ['plain', 'plain', 'hoops', 'sash', 'pinstripe']), c1: c2 === '#ffffff' ? '#f4f4f4' : '#ffffff', c2: c1 },
      third: { pattern: sPick(r, PATTERNS), c1: sPick(r, ['#1b1f2a', '#2e6b4f', '#f2c230', '#5b2a86', '#c8102e']), c2: c1 }
    };
  }
  function makeCrest(club) {
    const r = seeded(club.id * 17 + 9);
    return { shape: sPick(r, ['shield', 'round', 'classic']), pattern: sPick(r, ['plain', 'stripes', 'halves', 'sash']), c2: sPick(r, ['#ffffff', '#f2c230', '#111111']) };
  }

  function ensurePeople(state) {
    Object.values(state.players).forEach((p) => {
      if (!p.traits) p.traits = makeTraits(p.id);
      if (!p.look) p.look = makeLook(p.id, p.nat);
    });
    state.clubs.forEach((c) => {
      if (!c.kit) c.kit = makeKit(c);
      if (!c.crest) c.crest = makeCrest(c);
    });
  }

  function personality(p) {
    const t = p.traits || {};
    if (t.temper >= 16) return 'Volatile';
    if (t.pro >= 17 && t.temper <= 8) return 'Model professional';
    if (t.ambition >= 17) return 'Ambitious';
    if (t.loyalty >= 17) return 'Loyal';
    if (t.pressure >= 17) return 'Big-game player';
    if (t.pressure <= 4) return 'Nervous';
    if (t.pro <= 5) return 'Casual';
    return 'Balanced';
  }
  function mood(p) {
    const m = p.morale;
    return m >= 75 ? 'happy' : m >= 55 ? 'neutral' : m >= 40 ? 'worried' : 'angry';
  }

  // ---------- SVG drawing ----------
  let uid = 0;
  function shade(hex, amt) {
    const [r, g, b] = rgb(hex).map((v) => Math.max(0, Math.min(255, Math.round(v * amt))));
    return '#' + [r, g, b].map((v) => v.toString(16).padStart(2, '0')).join('');
  }

  function hairPath(style, col) {
    switch (style) {
      case 'bald': return '';
      case 'buzz': return `<path d="M27 40 Q28 18 50 16 Q72 18 73 40 Q66 30 50 29 Q34 30 27 40Z" fill="${col}" opacity=".85"/>`;
      case 'curly': return `<g fill="${col}">${[30, 38, 46, 54, 62, 70].map((x, i) => `<circle cx="${x}" cy="${24 - (i % 2) * 3}" r="8"/>`).join('')}<circle cx="27" cy="34" r="6"/><circle cx="73" cy="34" r="6"/></g>`;
      case 'long': return `<path d="M24 48 Q22 14 50 13 Q78 14 76 48 L76 62 Q72 44 70 34 Q50 26 30 34 Q28 44 24 62Z" fill="${col}"/>`;
      case 'quiff': return `<path d="M27 38 Q26 14 52 10 Q70 10 74 30 Q72 36 73 40 Q66 26 48 26 Q34 28 27 38Z" fill="${col}"/>`;
      case 'afro': return `<ellipse cx="50" cy="26" rx="29" ry="19" fill="${col}"/>`;
      default: return `<path d="M26 40 Q25 15 50 14 Q75 15 74 40 Q70 28 56 26 Q40 25 30 30 Q27 34 26 40Z" fill="${col}"/>`;
    }
  }
  function mouthFor(m) {
    switch (m) {
      case 'happy': return '<path d="M41 62 Q50 70 59 62" stroke="#5a2a22" stroke-width="2.4" fill="none" stroke-linecap="round"/>';
      case 'worried': return '<path d="M43 65 Q50 61 57 65" stroke="#5a2a22" stroke-width="2.2" fill="none" stroke-linecap="round"/>';
      case 'angry': return '<path d="M42 66 Q50 60 58 66" stroke="#5a2a22" stroke-width="2.6" fill="none" stroke-linecap="round"/>';
      default: return '<path d="M43 64 L57 64" stroke="#5a2a22" stroke-width="2.2" stroke-linecap="round"/>';
    }
  }
  function browsFor(m, col, thick) {
    const w = 2 + thick;
    const tilt = m === 'angry' ? [4, -3] : m === 'worried' ? [-3, 3] : [0, 0];
    return `<path d="M34 ${41 + tilt[1]} L45 ${41 + tilt[0]}" stroke="${col}" stroke-width="${w}" stroke-linecap="round"/>
      <path d="M55 ${41 + tilt[0]} L66 ${41 + tilt[1]}" stroke="${col}" stroke-width="${w}" stroke-linecap="round"/>`;
  }
  function faceSVG(p, m, shirt) {
    const L = p.look || makeLook(p.id, p.nat);
    m = m || mood(p);
    shirt = shirt || '#2a3b52';
    const skinD = shade(L.skin, 0.86);
    const beard = L.beard === 0 ? '' : L.beard === 1
      ? `<path d="M33 56 Q34 74 50 78 Q66 74 67 56 Q60 66 50 67 Q40 66 33 56Z" fill="${L.hairCol}" opacity=".35"/>`
      : L.beard === 2 ? `<path d="M33 54 Q33 78 50 81 Q67 78 67 54 Q62 68 50 68 Q38 68 33 54Z" fill="${L.hairCol}" opacity=".85"/>`
      : `<path d="M42 70 Q50 76 58 70 L57 76 Q50 80 43 76Z" fill="${L.hairCol}" opacity=".9"/>`;
    return `<svg viewBox="0 0 100 100" xmlns="http://www.w3.org/2000/svg" class="face" role="img" aria-label="Face of ${String(p.name || 'player').replace(/[<>"&]/g, '')}">
      <rect width="100" height="100" rx="14" fill="#1b2a3c"/>
      <path d="M14 100 Q16 82 36 78 L64 78 Q84 82 86 100Z" fill="${shirt}"/>
      <path d="M40 78 L50 90 L60 78" fill="none" stroke="${shade(shirt, 0.7)}" stroke-width="3"/>
      <rect x="42" y="64" width="16" height="16" rx="5" fill="${skinD}"/>
      <ellipse cx="27" cy="48" rx="5" ry="7" fill="${skinD}"/><ellipse cx="73" cy="48" rx="5" ry="7" fill="${skinD}"/>
      <ellipse cx="50" cy="46" rx="23" ry="28" fill="${L.skin}"/>
      ${hairPath(L.hair, L.hairCol)}
      ${beard}
      ${browsFor(m, L.hairCol === '#8a8a8a' ? '#555' : L.hairCol, L.brow)}
      <ellipse cx="40" cy="48" rx="3.2" ry="${m === 'happy' ? 2.4 : 3}" fill="#fff"/><ellipse cx="60" cy="48" rx="3.2" ry="${m === 'happy' ? 2.4 : 3}" fill="#fff"/>
      <circle cx="40" cy="48.4" r="1.9" fill="${L.eyes}"/><circle cx="60" cy="48.4" r="1.9" fill="${L.eyes}"/>
      <path d="M50 50 Q47 57 50 58 Q53 58 52 57" stroke="${skinD}" stroke-width="1.8" fill="none" stroke-linecap="round"/>
      ${mouthFor(m)}
    </svg>`;
  }

  function patternShapes(pattern, c2, w, h) {
    switch (pattern) {
      case 'stripes': return [0.18, 0.42, 0.66].map((x) => `<rect x="${x * w}" y="0" width="${w * 0.12}" height="${h}" fill="${c2}"/>`).join('');
      case 'pinstripe': return Array.from({ length: 9 }, (_, i) => `<rect x="${(i + 0.5) * w / 9}" y="0" width="${w * 0.015}" height="${h}" fill="${c2}"/>`).join('');
      case 'hoops': return [0.2, 0.45, 0.7].map((y) => `<rect x="0" y="${y * h}" width="${w}" height="${h * 0.12}" fill="${c2}"/>`).join('');
      case 'sash': return `<path d="M${w * 0.15} 0 L${w * 0.38} 0 L${w * 0.92} ${h} L${w * 0.69} ${h}Z" fill="${c2}"/>`;
      case 'halves': return `<rect x="${w / 2}" y="0" width="${w / 2}" height="${h}" fill="${c2}"/>`;
      default: return '';
    }
  }
  function kitSVG(kit, number) {
    const id = 'k' + (++uid);
    const body = 'M30 8 L40 4 Q50 10 60 4 L70 8 L92 20 L84 38 L74 33 L74 92 L26 92 L26 33 L16 38 L8 20Z';
    const trim = kit.c2 === kit.c1 ? contrast(kit.c1) : kit.c2;
    return `<svg viewBox="0 0 100 100" xmlns="http://www.w3.org/2000/svg" class="kit" role="img" aria-label="Kit">
      <defs><clipPath id="${id}"><path d="${body}"/></clipPath><linearGradient id="${id}g" x1="0" x2="1"><stop offset="0" stop-color="#000" stop-opacity=".18"/><stop offset=".5" stop-color="#fff" stop-opacity=".08"/><stop offset="1" stop-color="#000" stop-opacity=".2"/></linearGradient></defs>
      <g clip-path="url(#${id})"><rect width="100" height="100" fill="${kit.c1}"/>${patternShapes(kit.pattern, kit.c2, 100, 100)}<rect width="100" height="100" fill="url(#${id}g)"/></g>
      <path d="${body}" fill="none" stroke="rgba(0,0,0,.35)" stroke-width="1.5"/>
      <path d="M40 4 Q50 14 60 4" fill="none" stroke="${trim}" stroke-width="3"/>
      ${number != null ? `<text x="50" y="62" text-anchor="middle" font-size="26" font-weight="800" font-family="system-ui,sans-serif" fill="${contrast(kit.c1)}" stroke="${contrast(kit.c1) === '#ffffff' ? '#000' : '#fff'}" stroke-width="3" paint-order="stroke" stroke-opacity=".55">${number}</text>` : ''}
    </svg>`;
  }

  function crestSVG(club) {
    const cr = club.crest || makeCrest(club);
    const id = 'c' + (++uid);
    const shape = cr.shape === 'round' ? '<circle cx="50" cy="52" r="44"/>'
      : cr.shape === 'classic' ? '<path d="M10 10 L90 10 L90 50 Q90 82 50 96 Q10 82 10 50Z"/>'
      : '<path d="M50 4 L90 16 L86 58 Q80 84 50 97 Q20 84 14 58 L10 16Z"/>';
    const short = String(club.short).replace(/[<>&"]/g, '');
    return `<svg viewBox="0 0 100 100" xmlns="http://www.w3.org/2000/svg" class="crestsvg" role="img" aria-label="${short} badge">
      <defs><clipPath id="${id}">${shape}</clipPath></defs>
      <g clip-path="url(#${id})"><rect width="100" height="100" fill="${club.colour}"/>${patternShapes(cr.pattern, cr.c2, 100, 100).replace(/fill="/g, 'opacity=".28" fill="')}</g>
      <g fill="none" stroke="${cr.c2}" stroke-width="4">${shape}</g>
      <rect x="18" y="38" width="64" height="26" rx="4" fill="rgba(0,0,0,.35)"/>
      <text x="50" y="58" text-anchor="middle" font-size="20" font-weight="900" font-family="system-ui,sans-serif" fill="#fff" letter-spacing="1">${short}</text>
    </svg>`;
  }

  function clash(a, b) {
    const x = rgb(a.c1), y = rgb(b.c1);
    return Math.hypot(x[0] - y[0], x[1] - y[1], x[2] - y[2]) < 90;
  }
  // Pick a kit for the away side that does not clash with the home kit.
  function awayKit(home, away) {
    for (const k of ['home', 'away', 'third']) if (!clash(home.kit.home, away.kit[k])) return away.kit[k];
    return away.kit.third;
  }

  Object.assign(E, { seeded, makeTraits, makeLook, ensurePeople, personality, mood, faceSVG, kitSVG, crestSVG, clash, awayKit, contrast });
  if (typeof module !== 'undefined' && module.exports) module.exports = E;
})(typeof window !== 'undefined' ? window : globalThis);

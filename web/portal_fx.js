/* Projeto Primata AudioTech — Organic Painterly Backdrop + Psychedelic Liquid-Acid Scope + Analog DAW Canvas */
(function () {
  const prefersReduced = window.matchMedia && window.matchMedia('(prefers-reduced-motion: reduce)').matches;

  /* 1. Painterly Floating Watercolor / Ink-Wash Blobs Backdrop */
  const bg = document.getElementById('bg-canvas');
  if (bg && bg.getContext) {
    const ctx = bg.getContext('2d');
    let w = 0, h = 0, dpr = Math.min(window.devicePixelRatio || 1, 2);
    let mx = 0.5, my = 0.35;

    const blobs = [
      { x: 0.16, y: 0.2,  r: 230, col: '#c4ff2e', sp: 0.48 },
      { x: 0.84, y: 0.24, r: 240, col: '#ff476f', sp: 0.55 },
      { x: 0.74, y: 0.76, r: 220, col: '#2cf3e6', sp: 0.42 },
      { x: 0.26, y: 0.82, r: 210, col: '#9e5cff', sp: 0.50 },
      { x: 0.50, y: 0.50, r: 185, col: '#ffae34', sp: 0.36 }
    ];

    function resize() {
      w = window.innerWidth;
      h = window.innerHeight;
      bg.width = Math.floor(w * dpr);
      bg.height = Math.floor(h * dpr);
      ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    }
    resize();
    window.addEventListener('resize', resize, { passive: true });
    window.addEventListener('pointermove', (e) => {
      mx = e.clientX / Math.max(1, w);
      my = e.clientY / Math.max(1, h);
    }, { passive: true });

    let t = 0;
    function drawBg() {
      t += 0.008;
      ctx.clearRect(0, 0, w, h);
      blobs.forEach((b, i) => {
        ctx.save();
        ctx.globalAlpha = 0.11;
        ctx.fillStyle = b.col;
        ctx.filter = 'blur(42px)';
        ctx.beginPath();
        const cx = b.x * w + Math.sin(t * b.sp + i * 1.4) * 34 + (mx - 0.5) * 26;
        const cy = b.y * h + Math.cos(t * b.sp * 1.15 + i) * 26 + (my - 0.5) * 20;
        for (let k = 0; k <= 16; k++) {
          const a = (k / 16) * Math.PI * 2;
          const wb = 1 + 0.2 * Math.sin(a * 3 + t + i) + 0.12 * Math.cos(a * 5 - t * 1.3);
          const px = cx + Math.cos(a) * b.r * wb;
          const py = cy + Math.sin(a) * b.r * wb;
          if (k === 0) ctx.moveTo(px, py); else ctx.lineTo(px, py);
        }
        ctx.closePath();
        ctx.fill();
        ctx.restore();
      });
      if (!prefersReduced) requestAnimationFrame(drawBg);
    }
    drawBg();
  }

  /* 2. Truly Psychedelic Interactive Liquid-Acid Scope (AudioTech Hub Hero) */
  const heroScope = document.getElementById('hero-scope');
  if (heroScope && heroScope.getContext) {
    const ctx = heroScope.getContext('2d');
    const cw = heroScope.width, ch = heroScope.height;
    let cutoff = 0.48, resonance = 0.78, drag = false;

    ctx.fillStyle = '#090412';
    ctx.fillRect(0, 0, cw, ch);

    function updateFromEvent(e) {
      const rect = heroScope.getBoundingClientRect();
      cutoff = Math.max(0.06, Math.min(0.94, (e.clientX - rect.left) / rect.width));
      resonance = Math.max(0.15, Math.min(0.98, 1 - (e.clientY - rect.top) / rect.height));
      const read = document.getElementById('scope-readout');
      if (read) {
        const hz = Math.round(55 * Math.pow(200, cutoff));
        read.textContent = `Cutoff ${hz} Hz · Reso ${Math.round(resonance * 100)}% — arraste pra derreter o filtro!`;
      }
    }
    heroScope.addEventListener('pointerdown', (e) => { drag = true; updateFromEvent(e); });
    window.addEventListener('pointerup', () => { drag = false; });
    heroScope.addEventListener('pointermove', (e) => { if (drag) updateFromEvent(e); });

    let ph = 0;
    function drawPsyScope() {
      ph += 0.036 + cutoff * 0.025;

      /* Glowing motion persistence */
      ctx.fillStyle = 'rgba(10, 4, 20, 0.16)';
      ctx.fillRect(0, 0, cw, ch);

      /* Swirling oil-lamp plasma clouds driven by cutoff/reso */
      for (let b = 0; b < 4; b++) {
        const bx = cw * (0.15 + 0.7 * (0.5 + 0.5 * Math.sin(ph * 0.5 + b * 1.7 + cutoff * 3)));
        const by = ch * (0.5 + 0.36 * Math.cos(ph * 0.65 + b * 2.1));
        const hue = (ph * 52 + b * 88 + cutoff * 140) % 360;
        const r = 56 + resonance * 44;
        const g = ctx.createRadialGradient(bx, by, 4, bx, by, r);
        g.addColorStop(0, `hsla(${hue}, 100%, 58%, 0.30)`);
        g.addColorStop(0.55, `hsla(${(hue + 70) % 360}, 95%, 48%, 0.12)`);
        g.addColorStop(1, 'rgba(10,4,20,0)');
        ctx.fillStyle = g;
        ctx.beginPath(); ctx.arc(bx, by, r, 0, Math.PI * 2); ctx.fill();
      }

      /* Morphing Psychedelic Orbital Lissajous Ring */
      const cx = cw * (0.28 + cutoff * 0.44);
      const cy = ch * 0.5;
      ctx.beginPath();
      for (let i = 0; i <= 160; i++) {
        const u = (i / 160) * Math.PI * 2;
        const warp = 1 + (0.22 + resonance * 0.24) * Math.sin(u * 5 - ph * 2.1) + 0.14 * Math.cos(u * 3 + ph * 1.6);
        const rx = cx + Math.cos(u * 2 + ph * 0.7) * 66 * warp;
        const ry = cy + Math.sin(u * 3 - ph * 0.9) * 48 * warp;
        if (i === 0) ctx.moveTo(rx, ry); else ctx.lineTo(rx, ry);
      }
      const rh = (ph * 65 + 100) % 360;
      ctx.strokeStyle = `hsla(${rh}, 100%, 64%, 0.72)`;
      ctx.lineWidth = 2.2;
      ctx.shadowColor = `hsl(${rh}, 100%, 55%)`;
      ctx.shadowBlur = 12;
      ctx.stroke();

      /* Triple melting acid waveforms */
      for (let wIdx = 0; wIdx < 3; wIdx++) {
        const hue = (ph * 60 + wIdx * 110 + 75) % 360;
        ctx.beginPath();
        for (let x = 0; x <= cw; x += 2) {
          const u = x / cw;
          const env = Math.sin(u * Math.PI);
          const dist = u - cutoff;
          const peak = resonance * 46 * Math.exp(-(dist * dist) / 0.009);
          const sq = Math.sin(u * (16 + cutoff * 24) + ph * (1.7 + wIdx * 0.45)) * 22
                   + Math.sin(u * (44 + cutoff * 50) - ph * 2.8) * (10 + resonance * 12)
                   + Math.cos(u * 85 + ph * 4) * 5;
          const y = ch * 0.54 - peak * 0.65 + sq * env + (wIdx - 1) * 11 * Math.sin(u * 5 + ph);
          if (x === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
        }
        ctx.strokeStyle = `hsla(${hue}, 100%, 62%, 0.92)`;
        ctx.lineWidth = wIdx === 0 ? 2.6 : 1.5;
        ctx.shadowColor = `hsl(${hue}, 100%, 55%)`;
        ctx.shadowBlur = 10;
        ctx.stroke();
      }
      ctx.shadowBlur = 0;

      if (!prefersReduced) requestAnimationFrame(drawPsyScope);
    }
    drawPsyScope();
  }

  /* 3. MOONIX Hand-Crafted Analog Tape / Sketchbook DAW Canvas */
  const dawCanvas = document.getElementById('moonix-daw-canvas');
  if (dawCanvas && dawCanvas.getContext) {
    const ctx = dawCanvas.getContext('2d');
    const tracks = [
      { name: 'ACID ENGINE', col: '#c4ff2e', clips: [[0.04, 0.28], [0.36, 0.26], [0.66, 0.30]] },
      { name: 'SYNTH DRUMS', col: '#2cf3e6', clips: [[0.04, 0.44], [0.52, 0.44]] },
      { name: 'ANALOG PAD',  col: '#ffae34', clips: [[0.14, 0.34], [0.56, 0.36]] },
      { name: 'MASTER TAPE', col: '#ff476f', clips: [[0.04, 0.92]] }
    ];
    let head = 0.04, frame = 0;

    function drawDaw() {
      frame++;
      head += 0.0018;
      if (head > 0.96) head = 0.04;
      const cw = dawCanvas.width, ch = dawCanvas.height;
      ctx.fillStyle = '#120c1a';
      ctx.fillRect(0, 0, cw, ch);

      const headerH = 26, laneH = (ch - headerH - 12) / tracks.length;
      const leftW = 118, gridW = cw - leftW - 12;

      ctx.strokeStyle = 'rgba(244, 235, 216, 0.12)';
      ctx.fillStyle = '#bfb3a0';
      ctx.font = 'bold 10px "JetBrains Mono", Consolas, monospace';
      for (let b = 0; b <= 16; b++) {
        const x = leftW + (b / 16) * gridW;
        ctx.beginPath(); ctx.moveTo(x, headerH); ctx.lineTo(x, ch - 8); ctx.stroke();
        if (b % 4 === 0 && b < 16) ctx.fillText(`BAR ${b / 4 + 1}`, x + 4, 17);
      }

      tracks.forEach((tr, idx) => {
        const y0 = headerH + idx * laneH;
        ctx.fillStyle = idx % 2 === 0 ? 'rgba(244,235,216,0.03)' : 'rgba(0,0,0,0.16)';
        ctx.fillRect(8, y0 + 2, cw - 16, laneH - 4);
        ctx.fillStyle = tr.col;
        ctx.fillRect(8, y0 + 2, 4, laneH - 4);
        ctx.fillStyle = '#f4ebd8';
        ctx.fillText(tr.name, 18, y0 + laneH * 0.5 + 3);

        for (const [s, len] of tr.clips) {
          const cx = leftW + s * gridW, clw = len * gridW;
          const cy = y0 + 7, clh = laneH - 14;
          ctx.fillStyle = 'rgba(22, 16, 34, 0.9)';
          ctx.strokeStyle = tr.col;
          ctx.lineWidth = 1.6;
          ctx.beginPath(); ctx.roundRect(cx, cy, clw, clh, 7); ctx.fill(); ctx.stroke();

          ctx.beginPath();
          for (let px = 4; px < clw - 4; px += 3) {
            const u = px / clw;
            const amp = (Math.sin(u * 34 + idx * 2.2 + frame * 0.035) * 0.55 + Math.cos(u * 15 + idx) * 0.45) * (clh * 0.36);
            const wy = cy + clh * 0.5 + amp;
            if (px === 4) ctx.moveTo(cx + px, wy); else ctx.lineTo(cx + px, wy);
          }
          ctx.strokeStyle = tr.col;
          ctx.lineWidth = 1.4;
          ctx.stroke();
        }
      });

      const hx = leftW + head * gridW;
      ctx.strokeStyle = '#ff476f';
      ctx.lineWidth = 2.2;
      ctx.shadowColor = '#ff476f';
      ctx.shadowBlur = 10;
      ctx.beginPath(); ctx.moveTo(hx, headerH - 4); ctx.lineTo(hx, ch - 6); ctx.stroke();
      ctx.shadowBlur = 0;

      if (!prefersReduced) requestAnimationFrame(drawDaw);
    }
    drawDaw();
  }

  /* 4. Native HTML5 <dialog> Safe Flash Guide Modal */
  const dlg = document.getElementById('flash-guide-dialog');
  const openBtn = document.getElementById('btn-open-guide');
  const closeBtn = document.getElementById('btn-close-guide');
  if (dlg && openBtn) {
    openBtn.addEventListener('click', () => dlg.showModal());
    if (closeBtn) closeBtn.addEventListener('click', () => dlg.close());
    dlg.addEventListener('click', (e) => { if (e.target === dlg) dlg.close(); });
  }

  /* 5. Copy SHA-256 button */
  const copySha = document.getElementById('btn-copy-sha');
  if (copySha) {
    copySha.addEventListener('click', async () => {
      const box = document.getElementById('fwsc-sha-box');
      if (!box) return;
      const hash = box.dataset.sha || box.textContent;
      try {
        await navigator.clipboard.writeText(hash);
        const old = copySha.textContent;
        copySha.textContent = '✓ SHA-256 Copiado';
        setTimeout(() => { copySha.textContent = old; }, 1800);
      } catch (_) {}
    });
  }

  /* 6. Physical 3D Perspective Tilt + Directional Studio Lamp Glare */
  if (!prefersReduced) {
    document.querySelectorAll('.hero, .product-card, .dl-card').forEach((card) => {
      const tiltable = card.classList.contains('product-card');
      card.addEventListener('pointermove', (e) => {
        const r = card.getBoundingClientRect();
        const nx = (e.clientX - r.left) / r.width;
        const ny = (e.clientY - r.top) / r.height;
        card.style.setProperty('--lx', (nx * 100).toFixed(1) + '%');
        card.style.setProperty('--ly', (ny * 100).toFixed(1) + '%');
        if (tiltable) {
          card.style.setProperty('--rx', ((0.5 - ny) * 4.8).toFixed(2) + 'deg');
          card.style.setProperty('--ry', ((nx - 0.5) * 4.8).toFixed(2) + 'deg');
        }
      });
      card.addEventListener('pointerleave', () => {
        card.style.setProperty('--rx', '0deg');
        card.style.setProperty('--ry', '0deg');
      });
    });
  }
})();

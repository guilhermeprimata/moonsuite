(function () {
  const PAGE_ENC_LABELS = {
    1: ['NOTE', 'ACCENT', 'SLIDE', 'BPM'],       /* STEPS */
    2: ['CUT', 'RESO', 'ENV', 'DECAY'],          /* VOICE (LPF default) */
    3: ['CHAN', 'VOL', 'MUTE', 'SOLO'],          /* MIXER */
    4: ['D.FB', 'D.MIX', 'R.DEC', 'R.MIX'],      /* FX */
    5: ['PAT', 'BANK', 'BPM', 'SWING'],          /* SONG */
    6: ['DENS', 'ACC%', 'SLD%', 'SCALE'],        /* GEN */
    7: ['CHAN', 'AMT%', '—', '—'],               /* RAND */
    8: ['CLK', 'SWG', 'BPM', '—'],               /* GLOBAL */
    9: ['—', '—', '—', '—'],                     /* ABOUT */
    10: ['VOL1', 'VOL2', 'VOL3', 'VOL4'],        /* LIVE */
    11: ['TRK', 'LEN', 'FINE', 'ALL']            /* LENGTH */
  };

  const TRACK_NAMES = ['2:KICK', '4:RIDE', '5:CLAP', '6:HATS', '7:ACID A', '8:ACID B'];

  let audioUnlocked = false;
  let currentPage = 0;
  let statePtr = 0;
  let masterVol = 1.0;

  function markAudioLive() {
    if (!audioUnlocked) {
      audioUnlocked = true;
      const pill = document.getElementById('audio-pill');
      if (pill) {
        pill.textContent = '● AUDIO ENGINE LIVE';
        pill.classList.add('live');
      }
    }
  }

  window.mnaBtn = (id) => {
    markAudioLive();
    if (window.Module && Module._mna_web_btn) Module._mna_web_btn(id);
  };
  window.mnaKey = (id) => {
    markAudioLive();
    if (window.Module && Module._mna_web_key) Module._mna_web_key(id);
  };
  window.mnaKeyUp = (id) => {
    if (window.Module && Module._mna_web_key_up) Module._mna_web_key_up(id);
  };
  window.mnaEnc = (id, delta) => {
    markAudioLive();
    if (window.Module && Module._mna_web_enc) Module._mna_web_enc(id, delta);
  };
  window.mnaSetPage = (pageId) => {
    markAudioLive();
    if (window.Module && Module._mna_web_set_page) Module._mna_web_set_page(pageId);
  };

  /* Click on screen bezel wakes from splash/screensaver */
  const bezel = document.getElementById('screen-bezel');
  if (bezel) {
    bezel.addEventListener('pointerdown', () => {
      markAudioLive();
      if (window.Module && Module._mna_web_wake) Module._mna_web_wake();
    });
  }

  /* Wire all hardware panel buttons */
  document.querySelectorAll('.hw-btn').forEach((btn) => {
    btn.addEventListener('pointerdown', (e) => {
      e.preventDefault();
      btn.classList.add('pressed');
      if (btn.dataset.page !== undefined) {
        window.mnaSetPage(parseInt(btn.dataset.page, 10));
      } else if (btn.dataset.action === 'gen_or_rand') {
        /* Context-sensitive: Apply Random Mix when on RAND page, else Generate New Acid */
        window.mnaBtn(currentPage === 7 ? 8 : 6);
      } else if (btn.dataset.btn !== undefined) {
        window.mnaBtn(parseInt(btn.dataset.btn, 10));
      }
    });
    const rel = () => btn.classList.remove('pressed');
    btn.addEventListener('pointerup', rel);
    btn.addEventListener('pointerleave', rel);
    btn.addEventListener('pointercancel', rel);
  });

  /* Wire all 8 rotary knobs (MASTER pot + 7 endless encoders) with pointer drag & wheel */
  document.querySelectorAll('.knob').forEach((knob) => {
    const cap = knob.querySelector('.knob-cap');
    const kind = knob.dataset.kind;
    const isMaster = (kind === 'master');
    let angle = parseFloat(knob.dataset.angle || '0');
    let dragX = null;
    let dragY = null;
    let accum = 0;

    const setAngle = (deg) => {
      angle = deg;
      if (cap) cap.style.transform = `rotate(${angle}deg)`;
    };
    setAngle(angle);

    const applyDeltaSteps = (steps) => {
      if (steps === 0) return;
      markAudioLive();
      if (isMaster) {
        masterVol = Math.max(0.0, Math.min(1.4, masterVol + steps * 0.04));
        const pct = Math.round((masterVol / 1.4) * 100);
        setAngle(-135 + (masterVol / 1.4) * 270);
        const lbl = document.getElementById('lbl-master');
        if (lbl) lbl.textContent = pct + '%';
        if (window.Module && Module._mna_web_set_master) Module._mna_web_set_master(masterVol);
      } else {
        const encId = parseInt(knob.dataset.enc, 10);
        setAngle(angle + steps * 18);
        window.mnaEnc(encId, steps);
      }
    };

    let activePointerId = null;

    knob.addEventListener('pointerdown', (e) => {
      e.preventDefault();
      activePointerId = e.pointerId;
      try { knob.setPointerCapture(e.pointerId); } catch (_) {}
      knob.classList.add('dragging');
      dragX = e.clientX;
      dragY = e.clientY;
      accum = 0;
    });
    window.addEventListener('pointermove', (e) => {
      if (dragY === null) return;
      if (activePointerId !== null && e.pointerId !== activePointerId) return;
      const dy = dragY - e.clientY;          /* drag up = increase */
      const dx = (e.clientX - dragX) * 0.65; /* drag right = increase */
      dragX = e.clientX;
      dragY = e.clientY;
      accum += (Math.abs(dy) >= Math.abs(dx)) ? dy : dx;
      const encId = isMaster ? -1 : parseInt(knob.dataset.enc, 10);
      /* Snappy 5px/step for Cutoff/DJ/FX/Voice continuous sweeps; deliberate 14px/step for discrete Page/Channel selectors */
      const isDiscrete = (encId === 6) || (encId === 0 && (currentPage === 3 || currentPage === 7));
      const pxPerStep = isDiscrete ? 14 : 5;
      if (Math.abs(accum) >= pxPerStep) {
        const steps = Math.trunc(accum / pxPerStep);
        accum -= steps * pxPerStep;
        applyDeltaSteps(steps);
      }
    });
    const endDrag = (e) => {
      if (dragY === null) return;
      if (e && activePointerId !== null && e.pointerId !== undefined && e.pointerId !== activePointerId) return;
      activePointerId = null;
      dragX = null;
      dragY = null;
      accum = 0;
      knob.classList.remove('dragging');
    };
    window.addEventListener('pointerup', endDrag);
    window.addEventListener('pointercancel', endDrag);

    knob.addEventListener('wheel', (e) => {
      e.preventDefault();
      applyDeltaSteps(e.deltaY < 0 ? 1 : -1);
    }, { passive: false });
  });

  /* Build 27 Silicone Keys (F3..G5: 16 white + 11 black) exactly like the M-VAVE FM-1 */
  const piano = document.getElementById('fm1-piano');
  const keyLedEls = new Array(27);
  if (piano) {
    /* Chromatic pattern starting at F (MIDI 53..79 -> 27 keys) */
    const NAMES = ['F','F#','G','G#','A','A#','B','C','C#','D','D#','E'];
    const IS_BLACK = [0,1,0,1,0,1,0,0,1,0,1,0];

    let whiteCount = 0;
    const whiteIndices = [];
    for (let k = 0; k < 27; k++) {
      const m = k % 12;
      if (!IS_BLACK[m]) {
        const el = document.createElement('div');
        el.className = 's-key-white';
        el.dataset.key = String(k);
        const led = document.createElement('span');
        led.className = 'key-led';
        const num = document.createElement('span');
        num.className = 'key-num';
        num.textContent = k < 16 ? String(k + 1) : '';
        const note = document.createElement('span');
        note.className = 'key-note';
        note.textContent = NAMES[m];
        el.appendChild(led);
        el.appendChild(num);
        el.appendChild(note);
        piano.appendChild(el);
        keyLedEls[k] = led;
        whiteIndices.push(k);
        whiteCount++;
      }
    }

    /* Overlay 11 black keys aligned between their adjacent white keys */
    let wPos = 0;
    for (let k = 0; k < 27; k++) {
      const m = k % 12;
      if (!IS_BLACK[m]) {
        wPos++;
      } else {
        const el = document.createElement('div');
        el.className = 's-key-black';
        el.dataset.key = String(k);
        const leftPct = ((wPos - 0.34) / whiteCount) * 100;
        const widthPct = (0.68 / whiteCount) * 100;
        el.style.left = leftPct.toFixed(3) + '%';
        el.style.width = widthPct.toFixed(3) + '%';

        const led = document.createElement('span');
        led.className = 'key-led';
        const num = document.createElement('span');
        num.className = 'key-num';
        num.textContent = k < 16 ? String(k + 1) : '';
        el.appendChild(led);
        el.appendChild(num);
        piano.appendChild(el);
        keyLedEls[k] = led;
      }
    }

    piano.querySelectorAll('.s-key-white, .s-key-black').forEach((kEl) => {
      const kid = parseInt(kEl.dataset.key, 10);
      kEl.addEventListener('pointerdown', (e) => {
        e.preventDefault();
        kEl.classList.add('down');
        window.mnaKey(kid);
      });
      const up = () => {
        if (kEl.classList.contains('down')) {
          kEl.classList.remove('down');
          window.mnaKeyUp(kid);
        }
      };
      kEl.addEventListener('pointerup', up);
      kEl.addEventListener('pointerleave', up);
      kEl.addEventListener('pointercancel', up);
    });
  }

  /* Companion quick sliders (AcidGen & 8-channel RAND faders) */
  window.mnaGenCfg = () => {
    if (!window.Module || !Module._mna_web_set_acidgen) return;
    const d = parseInt(document.getElementById('gen-density').value, 10);
    const a = parseInt(document.getElementById('gen-accent').value, 10);
    const s = parseInt(document.getElementById('gen-slide').value, 10);
    const sc = parseInt(document.getElementById('gen-scale').value, 10);
    Module._mna_web_set_acidgen(d, a, s, sc);
  };

  const randDiv = document.getElementById('rand-faders');
  if (randDiv) {
    const chNames = ['1:Drums', '2:Kick', '3:Elsek', '4:Ride', '5:Clap', '6:Hats', '7:AcidA', '8:AcidB'];
    chNames.forEach((nm, idx) => {
      const lbl = document.createElement('label');
      lbl.style.fontSize = '0.75rem';
      lbl.textContent = nm + ' ';
      const inp = document.createElement('input');
      inp.type = 'range'; inp.min = '0'; inp.max = '100'; inp.value = '50';
      inp.style.width = '78px';
      inp.oninput = () => {
        if (window.Module && Module._mna_web_set_randmix) {
          Module._mna_web_set_randmix(idx, parseInt(inp.value, 10));
        }
      };
      lbl.appendChild(inp);
      randDiv.appendChild(lbl);
    });
  }

  /* PC keyboard shortcuts mirroring desktop simulator */
  window.addEventListener('keydown', (e) => {
    if (e.target && (e.target.tagName === 'INPUT' || e.target.tagName === 'SELECT')) return;
    const k = e.key.toLowerCase();
    if (e.code === 'Space') { e.preventDefault(); window.mnaBtn(0); }
    else if (e.key === 'ArrowRight') { e.preventDefault(); window.mnaBtn(1); }
    else if (e.key === 'ArrowLeft')  { e.preventDefault(); window.mnaBtn(2); }
    else if (e.key === 'Tab')        { e.preventDefault(); window.mnaBtn(3); }
    else if (k === 'g') window.mnaBtn(4);
    else if (k === 'h') window.mnaBtn(6);
    else if (k === 'j') window.mnaBtn(11);
    else if (k === 'k') window.mnaBtn(8);
    else if (k === 'q') window.mnaEnc(4, -2);
    else if (k === 'w') window.mnaEnc(4, 2);
    else if (k === 'a') window.mnaEnc(5, -2);
    else if (k === 's') window.mnaEnc(5, 2);
    else if (k >= '1' && k <= '8') window.mnaKey(parseInt(k, 10) - 1);
    else if ('zxcvbnm,'.includes(k)) window.mnaKey(8 + 'zxcvbnm,'.indexOf(k));
  });

  /* Live Hardware LED & Dynamic Label Sync Loop (30 fps) */
  function syncHardwarePanel() {
    if (window.Module && Module._mna_web_get_state && Module.HEAP32) {
      if (!statePtr) statePtr = Module._malloc(40);
      Module._mna_web_get_state(statePtr);
      const base = statePtr >> 2;
      const playing  = Module.HEAP32[base + 0];
      const page     = Module.HEAP32[base + 1];
      const trk      = Module.HEAP32[base + 2];
      const noteMode = Module.HEAP32[base + 3];
      const playhead = Module.HEAP32[base + 4];
      const actMask  = Module.HEAP32[base + 5];
      const accMask  = Module.HEAP32[base + 6];
      const sldMask  = Module.HEAP32[base + 7];
      const peakPct  = Module.HEAP32[base + 8];
      const bpm      = Module.HEAP32[base + 9];

      currentPage = page;

      /* Power/Peak LED */
      const pwr = document.getElementById('pwr-led');
      if (pwr) pwr.classList.toggle('on', peakPct > 8 || playing === 1);

      /* HUD status bar */
      const hud = document.getElementById('hud-readout');
      if (hud) {
        hud.textContent = `TRACK: ${TRACK_NAMES[trk] || 'TRACK'} · BPM: ${bpm} · MODE: ${noteMode ? 'PIANO' : 'STEPS'}`;
      }

      /* Dynamic parameter labels for right-side encoders P1..P4 */
      const lbls = PAGE_ENC_LABELS[page] || ['P1', 'P2', 'P3', 'P4'];
      for (let i = 0; i < 4; i++) {
        const el = document.getElementById(`enc${i}-lbl`);
        if (el) el.textContent = lbls[i];
      }

      /* Highlight active page button LED */
      [1, 2, 3, 4, 6, 7, 9].forEach((pid) => {
        const b = document.getElementById(`pbtn-${pid}`);
        if (b) b.classList.toggle('active-cyan', page === pid);
      });

      /* Play & Notes button LEDs */
      const pBtn = document.getElementById('fbtn-play');
      if (pBtn) pBtn.classList.toggle('active-acid', playing === 1);
      const nBtn = document.getElementById('fbtn-notes');
      if (nBtn) nBtn.classList.toggle('active-magenta', noteMode === 1);

      /* Update 16 step LEDs directly on the 27 silicone keys */
      for (let k = 0; k < 16; k++) {
        const led = keyLedEls[k];
        if (!led) continue;
        led.className = 'key-led';
        if (!noteMode) {
          if (k === playhead) {
            led.classList.add('playhead');
          } else if (actMask & (1 << k)) {
            if (accMask & (1 << k)) led.classList.add('step-acc');
            else if (sldMask & (1 << k)) led.classList.add('step-sld');
            else led.classList.add('step-on');
          }
        }
      }
    }
    requestAnimationFrame(syncHardwarePanel);
  }
  requestAnimationFrame(syncHardwarePanel);

  /* WebMIDI & SysEx Companion Handlers */
  let midiOut = null;
  const midiStatus = document.getElementById('midi-status');
  const flashBtn = document.getElementById('btn-flash');
  const flashStatus = document.getElementById('flash-status');
  let fwBytes = null;

  document.getElementById('btn-midi-connect').onclick = async () => {
    if (!navigator.requestMIDIAccess) {
      midiStatus.textContent = 'WebMIDI not supported in this browser (use Chrome/Edge).';
      return;
    }
    try {
      const access = await navigator.requestMIDIAccess({ sysex: true });
      const outs = Array.from(access.outputs.values());
      if (outs.length === 0) {
        midiStatus.textContent = 'WebMIDI enabled, no MIDI output devices found.';
        return;
      }
      midiOut = outs[0];
      midiStatus.textContent = 'Connected to: ' + midiOut.name;
      if (fwBytes) flashBtn.disabled = false;
    } catch (err) {
      midiStatus.textContent = 'WebMIDI permission denied: ' + err.message;
    }
  };

  document.getElementById('btn-export-syx').onclick = () => {
    if (!window.Module || !Module._mna_web_export_sysex) return;
    const maxLen = Module._mna_web_get_sysex_max();
    const ptr = Module._malloc(maxLen);
    const len = Module._mna_web_export_sysex(ptr, maxLen);
    const bytes = new Uint8Array(Module.HEAPU8.buffer, ptr, len).slice();
    Module._free(ptr);
    const blob = new Blob([bytes], { type: 'application/octet-stream' });
    const a = document.createElement('a');
    a.href = URL.createObjectURL(blob);
    a.download = 'moonacid_project.syx';
    a.click();
  };

  document.getElementById('file-syx').onchange = async (e) => {
    const file = e.target.files[0];
    if (!file || !window.Module || !Module._mna_web_import_sysex) return;
    const buf = new Uint8Array(await file.arrayBuffer());
    const ptr = Module._malloc(buf.length);
    Module.HEAPU8.set(buf, ptr);
    const ok = Module._mna_web_import_sysex(ptr, buf.length);
    Module._free(ptr);
    midiStatus.textContent = ok ? 'Project imported into FM-1 simulator!' : 'Invalid or corrupted .syx file.';
  };

  document.getElementById('file-fwsc').onchange = async (e) => {
    const file = e.target.files[0];
    if (!file) return;
    fwBytes = new Uint8Array(await file.arrayBuffer());
    const digest = await crypto.subtle.digest('SHA-256', fwBytes);
    const hex = Array.from(new Uint8Array(digest)).map(b => b.toString(16).padStart(2, '0')).join('');
    flashStatus.textContent = `${file.name} (${fwBytes.length} bytes) SHA-256: ${hex.slice(0, 16)}...`;
    if (midiOut) flashBtn.disabled = false;
  };

  flashBtn.onclick = () => {
    if (!fwBytes || !midiOut) return;
    if (!confirm('Flash firmware to connected MIDI device? Ensure you have a backup first.')) return;
    flashStatus.textContent = 'Ready: use felucca-bsp / M-UPGRADE compatible SysEx loader protocol.';
  };
})();

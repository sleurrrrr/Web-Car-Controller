(() => {
  "use strict";

  const CONTROL_CODES = new Set(["KeyW", "KeyA", "KeyS", "KeyD", "ArrowUp", "ArrowLeft", "ArrowDown", "ArrowRight"]);
  const HORN_CODES = new Set(["Space", "KeyY"]);
  const SPEED_PRESETS = { Digit1: 120, Digit2: 155, Digit3: 190, Digit4: 225, Digit5: 255 };

  const COMMAND_MAP = {
    F: { keys: "W / ↑", title: "Maju Lurus", detail: "Roda Kiri Maju + Roda Kanan Maju" },
    B: { keys: "S / ↓", title: "Mundur Lurus", detail: "Roda Kiri Mundur + Roda Kanan Mundur" },
    L: { keys: "A / ←", title: "Putar Kiri", detail: "Roda Kiri Mundur + Roda Kanan Maju" },
    R: { keys: "D / →", title: "Putar Kanan", detail: "Roda Kiri Maju + Roda Kanan Mundur" },
    G: { keys: "Maju + Kiri", title: "Maju Kiri", detail: "Roda Kiri Stop + Roda Kanan Maju" },
    H: { keys: "Maju + Kanan", title: "Maju Kanan", detail: "Roda Kiri Maju + Roda Kanan Stop" },
    I: { keys: "Mundur + Kiri", title: "Mundur Kiri", detail: "Roda Kiri Stop + Roda Kanan Mundur" },
    J: { keys: "Mundur + Kanan", title: "Mundur Kanan", detail: "Roda Kiri Mundur + Roda Kanan Stop" },
    S: { keys: "IDLE", title: "Berhenti (Stop)", detail: "Tekan WASD / Panah untuk jalan | Space klakson | U sensor | 1-5 speed" },
  };

  const pressedKeys = new Set();
  let lastCommand = "S";
  let ultrasonicEnabled = true;
  let ws = null;
  let reconnectTimer = null;
  let manualDisconnect = false;

  const hostInput = document.getElementById("ws-host");
  const bannerEl = document.getElementById("command-banner");
  const bannerKeysEl = document.getElementById("banner-keys");
  const bannerTitleEl = document.getElementById("banner-title");
  const bannerDetailEl = document.getElementById("banner-detail");
  const bannerCmdEl = document.getElementById("banner-cmd");
  const eventLogEl = document.getElementById("event-log");
  const clearLogBtn = document.getElementById("btn-clear-log");
  const connectBtn = document.getElementById("btn-connect");
  const statusPillEl = document.getElementById("connection-status");
  const statusDotEl = document.getElementById("status-dot");
  const sigBarsEl = document.getElementById("sig-bars");
  const hornBtn = document.getElementById("btn-horn");
  const spdSlider = document.getElementById("spd-slider");
  const spdLbl = document.getElementById("spd-lbl");

  const telDistanceEl = document.getElementById("tel-distance");
  const telBrakeEl = document.getElementById("tel-brake");
  const telSpeedEl = document.getElementById("tel-speed");
  const telAckEl = document.getElementById("tel-ack");
  const ultraBtn = document.getElementById("btn-ultra");
  const barDistEl = document.getElementById("bar-dist");
  const barSpdEl = document.getElementById("bar-spd");

  const keycapElements = new Map();
  document.querySelectorAll(".keycap[data-code]").forEach((el) => {
    keycapElements.set(el.dataset.code, el);
  });
  const comboElements = document.querySelectorAll(".combo-legend span[data-combo]");

  if (
    window.location.hostname &&
    window.location.hostname !== "localhost" &&
    window.location.hostname !== "127.0.0.1"
  ) {
    hostInput.value = window.location.hostname;
  }

  function resolveCommand(keys) {
    const up = keys.has("KeyW") || keys.has("ArrowUp");
    const down = keys.has("KeyS") || keys.has("ArrowDown");
    const left = keys.has("KeyA") || keys.has("ArrowLeft");
    const right = keys.has("KeyD") || keys.has("ArrowRight");

    const v = (up ? 1 : 0) - (down ? 1 : 0);
    const h = (right ? 1 : 0) - (left ? 1 : 0);

    if (v === 1 && h === 0) return "F";
    if (v === -1 && h === 0) return "B";
    if (v === 0 && h === -1) return "L";
    if (v === 0 && h === 1) return "R";
    if (v === 1 && h === -1) return "G";
    if (v === 1 && h === 1) return "H";
    if (v === -1 && h === -1) return "I";
    if (v === -1 && h === 1) return "J";
    return "S";
  }

  function formatTimestamp() {
    const now = new Date();
    const hh = String(now.getHours()).padStart(2, "0");
    const mm = String(now.getMinutes()).padStart(2, "0");
    const ss = String(now.getSeconds()).padStart(2, "0");
    const ms = String(now.getMilliseconds()).padStart(3, "0");
    return `${hh}:${mm}:${ss}.${ms}`;
  }

  function appendLog(typeClass, message) {
    const li = document.createElement("li");
    li.className = `type-${typeClass}`;

    const textSpan = document.createElement("span");
    textSpan.textContent = message;

    const timeSpan = document.createElement("span");
    timeSpan.className = "log-time";
    timeSpan.textContent = formatTimestamp();

    li.append(textSpan, timeSpan);
    eventLogEl.prepend(li);

    while (eventLogEl.children.length > 50) {
      eventLogEl.removeChild(eventLogEl.lastElementChild);
    }
  }

  function setConnectionUI(connected, labelText) {
    statusPillEl.dataset.connected = connected ? "true" : "false";
    statusPillEl.textContent = labelText;
    statusDotEl.classList.toggle("connected", connected);
    sigBarsEl.classList.toggle("on", connected);
    connectBtn.classList.toggle("connected", connected);
    connectBtn.textContent = connected ? "Putuskan" : "Hubungkan";

    if (!connected) {
      telDistanceEl.textContent = "-- cm";
      telBrakeEl.textContent = "STANDBY";
      telBrakeEl.dataset.alert = "false";
      telAckEl.textContent = "--";
      barDistEl.style.width = "0%";
      barDistEl.className = "tel-fill";
    }
  }

  function updateDistBar(dist, ultraOn, brake) {
    if (!ultraOn) {
      barDistEl.style.width = "0%";
      barDistEl.className = "tel-fill";
      return;
    }
    const pct = dist > 0 ? Math.max(10, Math.min(100, Math.round((dist / 80) * 100))) : 100;
    barDistEl.style.width = `${pct}%`;
    barDistEl.className = `tel-fill ${brake ? "danger" : (dist > 0 && dist <= 30 ? "warn" : "")}`;
  }

  function updateSpeedBar(spd) {
    const pct = Math.max(12, Math.min(100, Math.round(((Number(spd) - 100) / 155) * 100)));
    barSpdEl.style.width = `${pct}%`;
  }

  function syncUltrasonicUI(enabled) {
    ultrasonicEnabled = enabled;
    ultraBtn.classList.toggle("off", !enabled);
    ultraBtn.textContent = `Sensor Ultrasonik: ${enabled ? "ON" : "OFF"} [U]`;
    if (!enabled) {
      telDistanceEl.textContent = "NONAKTIF";
      telBrakeEl.textContent = "NONAKTIF";
      telBrakeEl.dataset.alert = "off";
      updateDistBar(0, false, false);
    }
  }

  function toggleUltrasonic() {
    const next = !ultrasonicEnabled;
    syncUltrasonicUI(next);
    sendWS(next ? "U1" : "U0");
    appendLog("SYS", `[SENSOR] -> '${next ? "U1" : "U0"}' (Ultrasonik ${next ? "ON" : "OFF"})`);
    ultraBtn.blur();
  }

  function sendWS(msg) {
    if (ws && ws.readyState === WebSocket.OPEN) {
      ws.send(msg);
    }
  }

  function connectWS() {
    if (ws && (ws.readyState === WebSocket.OPEN || ws.readyState === WebSocket.CONNECTING)) return;
    clearTimeout(reconnectTimer);
    manualDisconnect = false;

    const host = hostInput.value.trim() || "192.168.4.1";
    setConnectionUI(false, "Menghubungkan...");

    try {
      ws = new WebSocket(`ws://${host}:81/`);
    } catch (_) {
      setConnectionUI(false, "Gagal");
      return;
    }

    ws.onopen = () => {
      setConnectionUI(true, `Terhubung (${host})`);
      appendLog("SYS", `WebSocket terhubung ke ${host}:81`);
      sendWS(`V${spdSlider.value}`);
      sendWS("S");
    };

    ws.onmessage = (ev) => {
      const line = String(ev.data || "").trim();
      if (!line.startsWith("T:")) return;
      const parts = line.slice(2).split(",");
      if (parts.length < 4) return;

      const dist = Number(parts[0]);
      const brake = parts[2] === "1";
      const ultraOn = parts.length >= 5 ? parts[4] !== "0" : ultrasonicEnabled;

      syncUltrasonicUI(ultraOn);
      if (ultraOn) {
        telDistanceEl.textContent = dist > 0 ? `${dist} cm` : "Jauh / Aman";
        telBrakeEl.dataset.alert = brake ? "true" : "false";
        telBrakeEl.textContent = brake ? "AKTIF (<= 17 cm)" : "AMAN";
        updateDistBar(dist, true, brake);
      }
      telSpeedEl.textContent = `${parts[1]} / 255`;
      updateSpeedBar(parts[1]);
      const nextAck = `'${parts[3]}'`;
      if (telAckEl.textContent !== nextAck) {
        telAckEl.textContent = nextAck;
        telAckEl.classList.remove("flash");
        void telAckEl.offsetWidth;
        telAckEl.classList.add("flash");
      }
    };

    ws.onclose = () => {
      setConnectionUI(false, "Terputus");
      ws = null;
      if (!manualDisconnect) {
        reconnectTimer = setTimeout(connectWS, 1500);
      }
    };
  }

  function disconnectWS() {
    manualDisconnect = true;
    clearTimeout(reconnectTimer);
    releaseAllKeys();
    if (ws) {
      sendWS("S");
      ws.close();
      ws = null;
    }
    setConnectionUI(false, "Terputus");
    appendLog("SYS", "Koneksi WebSocket diputus.");
  }

  function syncKeyVisuals() {
    keycapElements.forEach((el, code) => {
      const alt = el.dataset.alt;
      el.classList.toggle("active", pressedKeys.has(code) || (alt && pressedKeys.has(alt)));
    });
  }

  function updateState() {
    syncKeyVisuals();
    const nextCmd = resolveCommand(pressedKeys);
    if (nextCmd === lastCommand) return;

    lastCommand = nextCmd;
    comboElements.forEach((el) => el.classList.toggle("on", el.dataset.combo === nextCmd));
    const meta = COMMAND_MAP[nextCmd];

    bannerEl.dataset.state = nextCmd;
    bannerKeysEl.textContent = meta.keys;
    bannerTitleEl.textContent = meta.title;
    bannerDetailEl.textContent = meta.detail;
    bannerCmdEl.textContent = `'${nextCmd}'`;

    sendWS(nextCmd);
    appendLog(nextCmd, `[${meta.keys}] -> '${nextCmd}' (${meta.title})`);
  }

  function setSpeed(val) {
    const clamped = Math.max(100, Math.min(255, Number(val)));
    spdSlider.value = String(clamped);
    spdLbl.textContent = `${clamped} / 255`;
    telSpeedEl.textContent = `${clamped} / 255`;
    updateSpeedBar(clamped);
    sendWS(`V${clamped}`);
  }

  function triggerHorn() {
    hornBtn.classList.add("active");
    sendWS("Y");
    appendLog("Y", "[KLAKSON] -> 'Y' (Tett Tett)");
    setTimeout(() => hornBtn.classList.remove("active"), 160);
  }

  function handleKeyDown(e) {
    if (e.target.tagName === "INPUT" && e.target.type !== "range") return;

    if (e.code in SPEED_PRESETS) {
      e.preventDefault();
      if (!e.repeat) {
        setSpeed(SPEED_PRESETS[e.code]);
        appendLog("SYS", `Speed preset -> ${SPEED_PRESETS[e.code]}/255`);
      }
      return;
    }

    if (HORN_CODES.has(e.code)) {
      e.preventDefault();
      if (!e.repeat) triggerHorn();
      return;
    }

    if (e.code === "KeyU") {
      e.preventDefault();
      if (!e.repeat) toggleUltrasonic();
      return;
    }

    if (!CONTROL_CODES.has(e.code)) return;
    if (e.target === spdSlider) spdSlider.blur();
    e.preventDefault();
    if (e.repeat) return;

    if (!pressedKeys.has(e.code)) {
      pressedKeys.add(e.code);
      updateState();
    }
  }

  function handleKeyUp(e) {
    if (!CONTROL_CODES.has(e.code)) return;
    if (e.target === spdSlider) spdSlider.blur();
    e.preventDefault();

    if (pressedKeys.delete(e.code)) {
      updateState();
    }
  }

  function releaseAllKeys() {
    if (pressedKeys.size === 0 && lastCommand === "S") return;
    pressedKeys.clear();
    updateState();
  }

  connectBtn.addEventListener("click", () => (ws ? disconnectWS() : connectWS()));
  ultraBtn.addEventListener("click", toggleUltrasonic);
  spdSlider.addEventListener("input", () => setSpeed(spdSlider.value));
  spdSlider.addEventListener("change", () => spdSlider.blur());
  spdSlider.addEventListener("pointerup", () => spdSlider.blur());

  window.addEventListener("keydown", handleKeyDown);
  window.addEventListener("keyup", handleKeyUp);
  window.addEventListener("blur", releaseAllKeys);
  window.addEventListener("beforeunload", releaseAllKeys);
  document.addEventListener("visibilitychange", () => {
    if (document.hidden) releaseAllKeys();
  });

  keycapElements.forEach((el, code) => {
    const press = (e) => {
      e.preventDefault();
      if (!pressedKeys.has(code)) {
        pressedKeys.add(code);
        updateState();
      }
    };
    const release = () => {
      if (pressedKeys.delete(code)) {
        updateState();
      }
    };

    el.addEventListener("pointerdown", press);
    el.addEventListener("pointerup", release);
    el.addEventListener("pointerleave", release);
    el.addEventListener("pointercancel", release);
  });

  hornBtn.addEventListener("pointerdown", (e) => {
    e.preventDefault();
    triggerHorn();
  });

  clearLogBtn.addEventListener("click", () => {
    eventLogEl.innerHTML = "";
  });

  function initStarfield() {
    const canvas = document.getElementById("bg-stars");
    if (!canvas) return;
    const ctx = canvas.getContext("2d");
    if (!ctx) return;

    const reduceMotion = window.matchMedia("(prefers-reduced-motion: reduce)").matches;
    const colors = ["#e2e8f0", "#22d3ee", "#34d399"];
    let w = 0;
    let h = 0;
    let stars = [];
    let meteor = null;
    let nextMeteorAt = performance.now() + 2500;

    function resize() {
      w = canvas.width = window.innerWidth;
      h = canvas.height = window.innerHeight;
      const count = Math.min(75, Math.max(35, Math.floor((w * h) / 22000)));
      stars = Array.from({ length: count }, (_, i) => ({
        x: Math.random() * w,
        y: Math.random() * h,
        r: 0.6 + Math.random() * 1.3,
        vx: 0.03 + Math.random() * 0.07,
        vy: -(0.07 + Math.random() * 0.18),
        phase: Math.random() * Math.PI * 2,
        speed: 0.015 + Math.random() * 0.025,
        color: i % 10 === 0 ? colors[2] : (i % 4 === 0 ? colors[1] : colors[0]),
      }));
    }

    function drawFrame(now) {
      ctx.clearRect(0, 0, w, h);

      for (const s of stars) {
        if (!reduceMotion) {
          s.x += s.vx;
          s.y += s.vy;
          s.phase += s.speed;
          if (s.y < -4) {
            s.y = h + 4;
            s.x = Math.random() * w;
          }
          if (s.x > w + 4) {
            s.x = -4;
          }
        }

        const alpha = 0.2 + 0.65 * (0.5 + 0.5 * Math.sin(s.phase));
        ctx.globalAlpha = alpha;
        ctx.fillStyle = s.color;
        ctx.beginPath();
        ctx.arc(s.x, s.y, s.r, 0, Math.PI * 2);
        ctx.fill();

        if (s.color !== colors[0] && s.r > 1.35) {
          ctx.globalAlpha = alpha * 0.25;
          ctx.beginPath();
          ctx.arc(s.x, s.y, s.r * 2.6, 0, Math.PI * 2);
          ctx.fill();
        }
      }

      if (!reduceMotion && !meteor && now >= nextMeteorAt) {
        meteor = {
          x: Math.random() * (w * 0.7),
          y: Math.random() * (h * 0.35),
          vx: 7.5,
          vy: 3.4,
          life: 0,
          maxLife: 28,
        };
      }

      if (meteor) {
        meteor.x += meteor.vx;
        meteor.y += meteor.vy;
        meteor.life++;
        const p = 1 - meteor.life / meteor.maxLife;
        const grad = ctx.createLinearGradient(
          meteor.x,
          meteor.y,
          meteor.x - meteor.vx * 7,
          meteor.y - meteor.vy * 7
        );
        grad.addColorStop(0, `rgba(34, 211, 238, ${0.85 * p})`);
        grad.addColorStop(1, "rgba(34, 211, 238, 0)");
        ctx.globalAlpha = 1;
        ctx.strokeStyle = grad;
        ctx.lineWidth = 1.6;
        ctx.beginPath();
        ctx.moveTo(meteor.x, meteor.y);
        ctx.lineTo(meteor.x - meteor.vx * 7, meteor.y - meteor.vy * 7);
        ctx.stroke();

        if (meteor.life >= meteor.maxLife) {
          meteor = null;
          nextMeteorAt = now + 3500 + Math.random() * 4000;
        }
      }

      ctx.globalAlpha = 1;
      if (!reduceMotion && !document.hidden) {
        requestAnimationFrame(drawFrame);
      }
    }

    resize();
    window.addEventListener("resize", resize);
    document.addEventListener("visibilitychange", () => {
      if (!document.hidden && !reduceMotion) {
        requestAnimationFrame(drawFrame);
      }
    });
    requestAnimationFrame(drawFrame);
  }

  initStarfield();
  connectWS();
})();

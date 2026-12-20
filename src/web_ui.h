#pragma once

#include <pgmspace.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="id">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0" />
  <title>WebCarController — Wi-Fi Zero-Delay</title>
  <style>
    :root {
      --bg: #0b101b;
      --surface: #131b2e;
      --surface-2: #1b253d;
      --border: #273454;
      --text: #e8eefc;
      --muted: #8fa1c7;
      --cyan: #22d3ee;
      --amber: #f59e0b;
      --rose: #fb7185;
      --emerald: #34d399;
      --idle: #64748b;
    }
    * { box-sizing: border-box; margin: 0; padding: 0; }
    body {
      font-family: "Segoe UI", system-ui, -apple-system, sans-serif;
      background:
        linear-gradient(rgba(34,211,238,0.03) 1px, transparent 1px),
        linear-gradient(90deg, rgba(34,211,238,0.03) 1px, transparent 1px),
        radial-gradient(circle at top, #14203b 0%, var(--bg) 60%);
      background-size: 36px 36px, 36px 36px, 100% 100%;
      color: var(--text);
      min-height: 100vh;
      padding: 18px;
    }
    .app { position: relative; z-index: 1; max-width: 1040px; margin: 0 auto; display: flex; flex-direction: column; gap: 16px; }
    #bg-stars { position: fixed; inset: 0; width: 100%; height: 100%; z-index: 0; pointer-events: none; }
    .topbar {
      position: relative; overflow: hidden;
      display: flex; flex-wrap: wrap; justify-content: space-between; align-items: center; gap: 12px;
      background: rgba(19,27,46,0.9); border: 1px solid var(--border); border-radius: 14px; padding: 14px 18px;
      box-shadow: 0 8px 28px rgba(0,0,0,0.3);
    }
    .topbar::before {
      content: ""; position: absolute; top: 0; left: -40%; width: 40%; height: 2px;
      background: linear-gradient(90deg, transparent, var(--cyan), var(--emerald), transparent);
      animation: topSweep 4.5s linear infinite;
    }
    .brand { display: flex; align-items: center; gap: 12px; }
    .dot {
      width: 12px; height: 12px; border-radius: 50%; background: var(--rose);
      box-shadow: 0 0 10px var(--rose); animation: pulseRose 2s ease-out infinite;
    }
    .dot.on {
      background: var(--emerald); box-shadow: 0 0 12px var(--emerald);
      animation: pulseEmerald 2s ease-out infinite;
    }
    h1 { font-size: 1.15rem; font-weight: 700; text-shadow: 0 0 14px rgba(34,211,238,0.22); }
    .sub { font-size: 0.82rem; color: var(--muted); }
    .conn { display: flex; align-items: center; gap: 8px; flex-wrap: wrap; }
    .ip-input {
      background: var(--bg); color: var(--text); border: 1px solid var(--border);
      border-radius: 8px; padding: 7px 10px; font-size: 0.84rem; width: 145px;
      transition: border-color 0.2s ease, box-shadow 0.2s ease;
    }
    .ip-input:focus { outline: none; border-color: var(--cyan); box-shadow: 0 0 10px rgba(34,211,238,0.28); }
    .pill {
      font-size: 0.8rem; font-weight: 600; color: var(--rose);
      background: rgba(251,113,133,0.12); border: 1px solid rgba(251,113,133,0.35);
      padding: 6px 12px; border-radius: 999px; transition: all 0.2s ease;
    }
    .pill.on {
      color: var(--emerald); background: rgba(52,211,153,0.12);
      border-color: rgba(52,211,153,0.45); box-shadow: 0 0 12px rgba(52,211,153,0.18);
    }
    .btn {
      appearance: none; background: var(--cyan); color: #07131d; border: none; border-radius: 9px;
      padding: 8px 14px; font-size: 0.84rem; font-weight: 700; cursor: pointer;
      transition: transform 0.12s ease, box-shadow 0.2s ease, filter 0.2s ease;
    }
    .btn:hover { box-shadow: 0 0 16px rgba(34,211,238,0.45); filter: brightness(1.06); }
    .btn.on { background: var(--surface-2); color: var(--rose); border: 1px solid rgba(251,113,133,0.45); }
    .btn.on:hover { box-shadow: 0 0 14px rgba(251,113,133,0.3); }
    .sig-bars { display: inline-flex; align-items: flex-end; gap: 2.5px; height: 14px; padding: 0 2px; }
    .sig-bars i {
      display: block; width: 3px; border-radius: 2px; background: var(--rose); opacity: 0.45;
      height: 4px; transition: background 0.2s ease, opacity 0.2s ease;
    }
    .sig-bars i:nth-child(2) { height: 8px; }
    .sig-bars i:nth-child(3) { height: 12px; }
    .sig-bars.on i {
      background: var(--emerald); opacity: 1; box-shadow: 0 0 8px rgba(52,211,153,0.6);
      animation: eqWave 1.1s ease-in-out infinite;
    }
    .sig-bars.on i:nth-child(2) { animation-delay: 0.18s; }
    .sig-bars.on i:nth-child(3) { animation-delay: 0.36s; }
    .grid { display: grid; grid-template-columns: 1fr 1fr; gap: 16px; }
    .card {
      background: rgba(19,27,46,0.9); border: 1px solid var(--border); border-radius: 14px; padding: 18px;
      transition: border-color 0.25s ease, box-shadow 0.25s ease;
    }
    .card:hover { border-color: #33466e; }
    .full { grid-column: 1 / -1; }
    .lbl { font-size: 0.72rem; font-weight: 700; letter-spacing: 1px; color: var(--muted); margin-bottom: 10px; }
    .banner {
      position: relative; overflow: hidden;
      background: var(--surface-2); border: 2px solid var(--idle); border-radius: 12px; padding: 18px;
      display: flex; flex-direction: column; align-items: center; text-align: center; gap: 6px;
      transition: border-color 0.12s ease, box-shadow 0.12s ease;
    }
    .banner::before {
      content: ""; position: absolute; top: 0; left: -35%; width: 35%; height: 100%; opacity: 0;
      background: linear-gradient(90deg, transparent, rgba(34,211,238,0.08), transparent);
      pointer-events: none;
    }
    .banner:not([data-state="S"])::before { opacity: 1; animation: bannerScan 2.6s ease-in-out infinite; }
    .banner::after {
      content: ""; position: absolute; left: 0; right: 0; bottom: 0; height: 2px; opacity: 0;
      background: linear-gradient(90deg, transparent, var(--cyan), transparent);
      transition: opacity 0.15s ease;
    }
    .dir-ring {
      position: relative; width: 52px; height: 52px; margin-bottom: 2px;
      display: grid; place-items: center;
    }
    .dir-orbit {
      position: absolute; inset: 0; border-radius: 50%;
      border: 1.5px dashed rgba(143,161,199,0.35);
      animation: spinOrbit 9s linear infinite;
    }
    .banner[data-state="F"] .dir-orbit, .banner[data-state="G"] .dir-orbit, .banner[data-state="H"] .dir-orbit {
      border-color: rgba(34,211,238,0.7); box-shadow: inset 0 0 10px rgba(34,211,238,0.2);
    }
    .banner[data-state="L"] .dir-orbit, .banner[data-state="R"] .dir-orbit {
      border-color: rgba(245,158,11,0.7); box-shadow: inset 0 0 10px rgba(245,158,11,0.2);
    }
    .banner[data-state="B"] .dir-orbit, .banner[data-state="I"] .dir-orbit, .banner[data-state="J"] .dir-orbit {
      border-color: rgba(251,113,133,0.7); box-shadow: inset 0 0 10px rgba(251,113,133,0.2);
    }
    .dir-core {
      width: 10px; height: 10px; border-radius: 50%; background: var(--idle);
      box-shadow: 0 0 8px var(--idle); transition: background 0.12s ease, box-shadow 0.12s ease;
    }
    .banner[data-state="F"] .dir-core, .banner[data-state="G"] .dir-core, .banner[data-state="H"] .dir-core {
      background: var(--cyan); box-shadow: 0 0 12px var(--cyan);
    }
    .banner[data-state="L"] .dir-core, .banner[data-state="R"] .dir-core {
      background: var(--amber); box-shadow: 0 0 12px var(--amber);
    }
    .banner[data-state="B"] .dir-core, .banner[data-state="I"] .dir-core, .banner[data-state="J"] .dir-core {
      background: var(--rose); box-shadow: 0 0 12px var(--rose);
    }
    .dir-needle {
      position: absolute; inset: 4px; opacity: 0;
      transition: transform 0.08s ease-out, opacity 0.1s ease;
    }
    .dir-needle::before {
      content: ""; position: absolute; top: 0; left: 50%; transform: translateX(-50%);
      width: 6px; height: 12px; border-radius: 3px; background: var(--cyan);
      box-shadow: 0 0 10px var(--cyan);
    }
    .banner[data-state="F"] .dir-needle { opacity: 1; transform: rotate(0deg); }
    .banner[data-state="H"] .dir-needle { opacity: 1; transform: rotate(45deg); }
    .banner[data-state="R"] .dir-needle { opacity: 1; transform: rotate(90deg); }
    .banner[data-state="J"] .dir-needle { opacity: 1; transform: rotate(135deg); }
    .banner[data-state="B"] .dir-needle { opacity: 1; transform: rotate(180deg); }
    .banner[data-state="I"] .dir-needle { opacity: 1; transform: rotate(225deg); }
    .banner[data-state="L"] .dir-needle { opacity: 1; transform: rotate(270deg); }
    .banner[data-state="G"] .dir-needle { opacity: 1; transform: rotate(315deg); }
    .banner[data-state="L"] .dir-needle::before, .banner[data-state="R"] .dir-needle::before {
      background: var(--amber); box-shadow: 0 0 10px var(--amber);
    }
    .banner[data-state="B"] .dir-needle::before, .banner[data-state="I"] .dir-needle::before, .banner[data-state="J"] .dir-needle::before {
      background: var(--rose); box-shadow: 0 0 10px var(--rose);
    }
    .banner[data-state="F"], .banner[data-state="G"], .banner[data-state="H"] {
      border-color: var(--cyan); animation: glowCyan 1.8s ease-in-out infinite;
    }
    .banner[data-state="F"]::after, .banner[data-state="G"]::after, .banner[data-state="H"]::after { opacity: 1; }
    .banner[data-state="L"], .banner[data-state="R"] {
      border-color: var(--amber); animation: glowAmber 1.8s ease-in-out infinite;
    }
    .banner[data-state="L"]::after, .banner[data-state="R"]::after {
      opacity: 1; background: linear-gradient(90deg, transparent, var(--amber), transparent);
    }
    .banner[data-state="B"], .banner[data-state="I"], .banner[data-state="J"] {
      border-color: var(--rose); animation: glowRose 1.8s ease-in-out infinite;
    }
    .banner[data-state="B"]::after, .banner[data-state="I"]::after, .banner[data-state="J"]::after {
      opacity: 1; background: linear-gradient(90deg, transparent, var(--rose), transparent);
    }
    .b-keys { font-size: 0.95rem; font-weight: 800; letter-spacing: 2px; padding: 4px 14px; border-radius: 999px; background: rgba(255,255,255,0.08); }
    .b-title { font-size: 1.45rem; font-weight: 800; }
    .b-detail { font-size: 0.9rem; color: var(--muted); }
    .badge {
      margin-top: 4px; display: inline-flex; align-items: center; gap: 8px; font-size: 0.85rem;
      color: var(--muted); background: var(--bg); border: 1px solid var(--border); padding: 5px 12px; border-radius: 8px;
    }
    .badge code { font-size: 0.95rem; font-weight: 700; color: var(--cyan); text-shadow: 0 0 8px rgba(34,211,238,0.5); }
    .tel-grid { display: grid; grid-template-columns: repeat(4, 1fr); gap: 12px; }
    .tel-item {
      position: relative; overflow: hidden;
      background: var(--surface-2); border: 1px solid var(--border); border-radius: 10px;
      padding: 12px; display: flex; flex-direction: column; gap: 6px;
      transition: border-color 0.2s ease, box-shadow 0.2s ease;
    }
    .tel-item::before {
      content: ""; position: absolute; top: 0; left: 12px; right: 12px; height: 1px;
      background: linear-gradient(90deg, transparent, rgba(34,211,238,0.35), transparent);
      opacity: 0.45; transition: opacity 0.2s ease;
    }
    .tel-item:hover { border-color: rgba(34,211,238,0.4); box-shadow: 0 0 16px rgba(34,211,238,0.1); }
    .tel-item:hover::before { opacity: 1; }
    .tel-lbl { font-size: 0.75rem; color: var(--muted); }
    .tel-val { font-size: 1.15rem; font-weight: 700; }
    .tel-val.flash { animation: ackFlash 0.24s ease-out; }
    .tel-track {
      width: 100%; height: 3px; border-radius: 999px; background: rgba(255,255,255,0.07);
      overflow: hidden; margin-top: 2px;
    }
    .tel-fill {
      position: relative; height: 100%; width: 0%; border-radius: 999px; background: var(--cyan);
      box-shadow: 0 0 8px var(--cyan); transition: width 0.16s ease-out, background 0.16s ease, box-shadow 0.16s ease;
    }
    .tel-fill.spd {
      width: 65%; background: linear-gradient(90deg, var(--cyan), var(--emerald));
      box-shadow: 0 0 8px rgba(34,211,238,0.65);
    }
    .tel-fill.spd::after {
      content: ""; position: absolute; top: 0; right: -12px; width: 24px; height: 100%;
      background: linear-gradient(90deg, transparent, rgba(255,255,255,0.85), transparent);
      animation: barShimmer 2.2s linear infinite;
    }
    .tel-fill.warn { background: var(--amber); box-shadow: 0 0 8px var(--amber); }
    .tel-fill.danger { background: var(--rose); box-shadow: 0 0 10px var(--rose); }
    .alert-on { color: var(--rose); text-shadow: 0 0 10px rgba(251,113,133,0.65); animation: alertBlink 0.9s ease-in-out infinite; }
    .alert-ok { color: var(--emerald); text-shadow: 0 0 10px rgba(52,211,153,0.35); animation: softGlowText 2.8s ease-in-out infinite; }
    .alert-off { color: var(--amber); }
    .tel-hdr { display: flex; justify-content: space-between; align-items: center; gap: 10px; margin-bottom: 10px; flex-wrap: wrap; }
    .tel-hdr .lbl { margin-bottom: 0; display: inline-flex; align-items: center; gap: 8px; }
    .live-dot {
      width: 7px; height: 7px; border-radius: 50%; background: var(--cyan);
      box-shadow: 0 0 8px var(--cyan); animation: pulseCyan 2s ease-out infinite;
    }
    .btn-ultra {
      appearance: none; border-radius: 999px; padding: 6px 14px; font-size: 0.8rem; font-weight: 700; cursor: pointer;
      background: rgba(52,211,153,0.14); color: var(--emerald); border: 1px solid rgba(52,211,153,0.45);
      box-shadow: 0 0 12px rgba(52,211,153,0.16); transition: all 0.2s ease;
      animation: ultraBreath 2.6s ease-in-out infinite;
    }
    .btn-ultra:hover { box-shadow: 0 0 18px rgba(52,211,153,0.38); }
    .btn-ultra.off {
      background: rgba(245,158,11,0.14); color: var(--amber); border-color: rgba(245,158,11,0.45);
      box-shadow: 0 0 12px rgba(245,158,11,0.14); animation: none;
    }
    .wasd {
      display: grid; grid-template-columns: repeat(3, 94px); grid-template-rows: repeat(2, 80px);
      gap: 10px; justify-content: center; margin: 6px 0 12px;
    }
    .keycap {
      appearance: none; background: var(--surface-2); color: var(--text); border: 1px solid var(--border);
      border-bottom: 4px solid #0a0f1c; border-radius: 12px; display: flex; flex-direction: column;
      align-items: center; justify-content: center; gap: 4px; cursor: pointer; user-select: none;
      transition: transform 0.04s ease-out, border-color 0.14s ease, box-shadow 0.14s ease, background 0.08s ease;
    }
    .keycap[data-code="KeyW"] { box-shadow: 0 0 10px rgba(34,211,238,0.08); border-color: rgba(34,211,238,0.28); }
    .keycap[data-code="KeyS"] { box-shadow: 0 0 10px rgba(251,113,133,0.08); border-color: rgba(251,113,133,0.28); }
    .keycap[data-code="KeyA"], .keycap[data-code="KeyD"] { box-shadow: 0 0 10px rgba(245,158,11,0.08); border-color: rgba(245,158,11,0.28); }
    .keycap:hover { border-color: rgba(34,211,238,0.55); box-shadow: 0 0 14px rgba(34,211,238,0.18); }
    .keycap.active {
      background: rgba(34,211,238,0.22); border-color: var(--cyan); border-bottom-width: 2px;
      transform: translateY(2px);
      box-shadow: 0 0 20px rgba(34,211,238,0.48), inset 0 0 10px rgba(34,211,238,0.22);
    }
    .keycap.active .k-let { color: #cffafe; text-shadow: 0 0 10px rgba(34,211,238,0.85); }
    .keycap[data-code="KeyS"].active {
      background: rgba(251,113,133,0.22); border-color: var(--rose);
      box-shadow: 0 0 20px rgba(251,113,133,0.48), inset 0 0 10px rgba(251,113,133,0.22);
    }
    .keycap[data-code="KeyS"].active .k-let { color: #ffe4e6; text-shadow: 0 0 10px rgba(251,113,133,0.85); }
    .keycap[data-code="KeyA"].active, .keycap[data-code="KeyD"].active {
      background: rgba(245,158,11,0.22); border-color: var(--amber);
      box-shadow: 0 0 20px rgba(245,158,11,0.48), inset 0 0 10px rgba(245,158,11,0.22);
    }
    .keycap[data-code="KeyA"].active .k-let, .keycap[data-code="KeyD"].active .k-let {
      color: #fef3c7; text-shadow: 0 0 10px rgba(245,158,11,0.85);
    }
    .horn {
      position: relative; overflow: visible; width: 100%; max-width: 302px; margin: 0 auto 12px; padding: 10px 14px; flex-direction: row; gap: 10px;
      border-color: rgba(52,211,153,0.28); box-shadow: 0 0 10px rgba(52,211,153,0.08);
    }
    .horn::after {
      content: ""; position: absolute; inset: -2px; border-radius: 13px; border: 1.5px solid var(--emerald);
      opacity: 0; pointer-events: none;
    }
    .horn.active::after { animation: hornWave 0.35s ease-out; }
    .horn.active {
      background: rgba(52,211,153,0.22); border-color: var(--emerald);
      box-shadow: 0 0 20px rgba(52,211,153,0.48), inset 0 0 10px rgba(52,211,153,0.22);
    }
    .horn.active .k-let { color: #d1fae5; text-shadow: 0 0 10px rgba(52,211,153,0.85); }
    .k-let { font-size: 1.18rem; font-weight: 800; line-height: 1; }
    .horn .k-let { font-size: 0.95rem; }
    .k-hint { font-size: 0.72rem; color: var(--muted); }
    .speed-box {
      border-top: 1px solid var(--border); padding-top: 12px; margin-bottom: 12px;
      display: flex; flex-direction: column; gap: 8px;
    }
    .speed-row { display: flex; justify-content: space-between; align-items: center; font-size: 0.84rem; }
    input[type="range"] {
      -webkit-appearance: none; appearance: none; width: 100%; height: 6px; border-radius: 999px;
      background: linear-gradient(90deg, rgba(34,211,238,0.35), rgba(52,211,153,0.45));
      outline: none; cursor: pointer;
    }
    input[type="range"]::-webkit-slider-thumb {
      -webkit-appearance: none; appearance: none; width: 16px; height: 16px; border-radius: 50%;
      background: #0b101b; border: 2px solid var(--cyan);
      box-shadow: 0 0 10px var(--cyan); transition: transform 0.12s ease, box-shadow 0.12s ease;
    }
    input[type="range"]::-webkit-slider-thumb:hover { transform: scale(1.15); box-shadow: 0 0 16px var(--cyan); }
    .legend {
      display: grid; grid-template-columns: 1fr 1fr; gap: 6px 12px; font-size: 0.78rem;
      color: var(--muted); border-top: 1px solid var(--border); padding-top: 10px;
    }
    .legend span {
      padding: 3px 6px; border-radius: 6px; border: 1px solid transparent; transition: all 0.14s ease;
    }
    .legend span.on {
      color: #cffafe; border-color: rgba(34,211,238,0.45);
      background: rgba(34,211,238,0.1); box-shadow: 0 0 10px rgba(34,211,238,0.18);
    }
    .log-card { display: flex; flex-direction: column; }
    .log-hdr { display: flex; justify-content: space-between; align-items: center; margin-bottom: 10px; }
    .log-hdr .lbl { margin-bottom: 0; display: inline-flex; align-items: center; gap: 8px; }
    .btn-clr {
      background: transparent; color: var(--muted); border: 1px solid var(--border); border-radius: 6px;
      padding: 4px 10px; font-size: 0.75rem; cursor: pointer; transition: all 0.18s ease;
    }
    .btn-clr:hover { color: var(--cyan); border-color: rgba(34,211,238,0.5); box-shadow: 0 0 10px rgba(34,211,238,0.2); }
    .log {
      list-style: none; flex: 1; max-height: 310px; overflow-y: auto; padding-right: 4px; display: flex; flex-direction: column;
      gap: 6px; font-family: ui-monospace, Consolas, monospace; font-size: 0.79rem;
      scrollbar-width: thin; scrollbar-color: rgba(34,211,238,0.4) transparent;
    }
    .log::-webkit-scrollbar { width: 5px; }
    .log::-webkit-scrollbar-track { background: rgba(255,255,255,0.03); border-radius: 999px; }
    .log::-webkit-scrollbar-thumb {
      background: rgba(34,211,238,0.35); border-radius: 999px;
    }
    .log::-webkit-scrollbar-thumb:hover { background: rgba(34,211,238,0.65); }
    .log li {
      background: var(--surface-2); border-left: 3px solid var(--idle); padding: 6px 10px;
      border-radius: 6px; display: flex; justify-content: space-between; gap: 10px;
      animation: logSlide 0.14s ease-out; transition: background 0.15s ease;
    }
    .log li:first-child { animation: logSlide 0.14s ease-out, newEntryGlow 0.9s ease-out; }
    .log li:hover { background: #222e4c; }
    .log li.t-F, .log li.t-G, .log li.t-H { border-left-color: var(--cyan); }
    .log li.t-L, .log li.t-R { border-left-color: var(--amber); }
    .log li.t-B, .log li.t-I, .log li.t-J { border-left-color: var(--rose); }
    .log li.t-Y, .log li.t-SYS { border-left-color: var(--emerald); }
    .l-time { color: var(--muted); flex-shrink: 0; }
    @keyframes topSweep { 0% { left: -40%; } 100% { left: 100%; } }
    @keyframes pulseEmerald {
      0% { box-shadow: 0 0 8px var(--emerald), 0 0 0 0 rgba(52,211,153,0.55); }
      70% { box-shadow: 0 0 14px var(--emerald), 0 0 0 8px rgba(52,211,153,0); }
      100% { box-shadow: 0 0 8px var(--emerald), 0 0 0 0 rgba(52,211,153,0); }
    }
    @keyframes pulseRose {
      0% { box-shadow: 0 0 8px var(--rose), 0 0 0 0 rgba(251,113,133,0.45); }
      70% { box-shadow: 0 0 12px var(--rose), 0 0 0 7px rgba(251,113,133,0); }
      100% { box-shadow: 0 0 8px var(--rose), 0 0 0 0 rgba(251,113,133,0); }
    }
    @keyframes glowCyan {
      0%, 100% { box-shadow: 0 0 16px rgba(34,211,238,0.18); }
      50% { box-shadow: 0 0 28px rgba(34,211,238,0.34); }
    }
    @keyframes glowAmber {
      0%, 100% { box-shadow: 0 0 16px rgba(245,158,11,0.18); }
      50% { box-shadow: 0 0 28px rgba(245,158,11,0.34); }
    }
    @keyframes glowRose {
      0%, 100% { box-shadow: 0 0 16px rgba(251,113,133,0.18); }
      50% { box-shadow: 0 0 28px rgba(251,113,133,0.34); }
    }
    @keyframes alertBlink {
      0%, 100% { opacity: 1; text-shadow: 0 0 12px rgba(251,113,133,0.8); }
      50% { opacity: 0.65; text-shadow: 0 0 4px rgba(251,113,133,0.3); }
    }
    @keyframes logSlide {
      from { opacity: 0; transform: translateX(-8px); }
      to { opacity: 1; transform: translateX(0); }
    }
    @keyframes spinOrbit {
      from { transform: rotate(0deg); }
      to { transform: rotate(360deg); }
    }
    @keyframes bannerScan {
      0% { left: -35%; }
      100% { left: 100%; }
    }
    @keyframes eqWave {
      0%, 100% { transform: scaleY(0.55); opacity: 0.65; }
      50% { transform: scaleY(1.15); opacity: 1; }
    }
    @keyframes hornWave {
      0% { opacity: 0.75; transform: scale(1); }
      100% { opacity: 0; transform: scale(1.07, 1.32); }
    }
    @keyframes pulseCyan {
      0% { box-shadow: 0 0 6px var(--cyan), 0 0 0 0 rgba(34,211,238,0.55); }
      70% { box-shadow: 0 0 10px var(--cyan), 0 0 0 6px rgba(34,211,238,0); }
      100% { box-shadow: 0 0 6px var(--cyan), 0 0 0 0 rgba(34,211,238,0); }
    }
    @keyframes ultraBreath {
      0%, 100% { box-shadow: 0 0 10px rgba(52,211,153,0.15); }
      50% { box-shadow: 0 0 18px rgba(52,211,153,0.34); }
    }
    @keyframes barShimmer {
      0% { transform: translateX(-120%); }
      100% { transform: translateX(650%); }
    }
    @keyframes softGlowText {
      0%, 100% { text-shadow: 0 0 8px rgba(52,211,153,0.28); }
      50% { text-shadow: 0 0 14px rgba(52,211,153,0.62); }
    }
    @keyframes ackFlash {
      0% { color: var(--cyan); text-shadow: 0 0 12px var(--cyan); transform: scale(1.08); }
      100% { color: var(--text); text-shadow: none; transform: scale(1); }
    }
    @keyframes newEntryGlow {
      0% { box-shadow: inset 0 0 14px rgba(34,211,238,0.22); }
      100% { box-shadow: inset 0 0 0 rgba(34,211,238,0); }
    }
    @media (prefers-reduced-motion: reduce) {
      *, *::before, *::after { animation: none !important; transition-duration: 0.01ms !important; }
    }
    @media (max-width: 780px) { .grid { grid-template-columns: 1fr; } .tel-grid { grid-template-columns: repeat(2, 1fr); } }
  </style>
</head>
<body>
  <canvas id="bg-stars" aria-hidden="true"></canvas>
  <div class="app">
    <header class="topbar">
      <div class="brand">
        <span class="dot" id="dot"></span>
        <div>
          <h1>WebCarController</h1>
          <p class="sub">Wi-Fi AP ("mobil remot ngawi") + WebSocket Zero-Delay</p>
        </div>
      </div>
      <div class="conn">
        <span class="sig-bars" id="sig-bars" aria-hidden="true"><i></i><i></i><i></i></span>
        <input class="ip-input" id="ws-host" type="text" value="192.168.4.1" aria-label="IP ESP32" />
        <span class="pill" id="pill">Terputus</span>
        <button type="button" class="btn" id="btn-conn">Hubungkan</button>
      </div>
    </header>

    <main class="grid">
      <section class="card full" aria-live="polite">
        <div class="lbl">PEMBERITAHUAN PERINTAH AKTIF</div>
        <div class="banner" id="banner" data-state="S">
          <div class="dir-ring" aria-hidden="true">
            <span class="dir-orbit"></span>
            <span class="dir-needle"></span>
            <span class="dir-core"></span>
          </div>
          <div class="b-keys" id="b-keys">IDLE</div>
          <div class="b-title" id="b-title">Tidak Ada Tombol Ditekan</div>
          <div class="b-detail" id="b-detail">Tekan WASD / Panah untuk jalan | Space klakson | U sensor | 1-5 speed</div>
          <div class="badge"><span>CMD ESP32:</span><code id="b-cmd">'S'</code></div>
        </div>
      </section>

      <section class="card full">
        <div class="tel-hdr">
          <span class="lbl"><span class="live-dot" aria-hidden="true"></span>TELEMETRI REAL-TIME ESP32</span>
          <button type="button" class="btn-ultra" id="btn-ultra">Sensor Ultrasonik: ON [U]</button>
        </div>
        <div class="tel-grid">
          <div class="tel-item"><span class="tel-lbl">Jarak Depan (HC-SR04)</span><strong class="tel-val" id="t-dist">-- cm</strong><div class="tel-track"><div class="tel-fill" id="bar-dist"></div></div></div>
          <div class="tel-item"><span class="tel-lbl">Auto-Brake (&le; 17 cm)</span><strong class="tel-val alert-ok" id="t-brake">STANDBY</strong></div>
          <div class="tel-item"><span class="tel-lbl">Batas Speed (PWM)</span><strong class="tel-val" id="t-spd">200 / 255</strong><div class="tel-track"><div class="tel-fill spd" id="bar-spd"></div></div></div>
          <div class="tel-item"><span class="tel-lbl">Ack ESP32</span><strong class="tel-val" id="t-ack">--</strong></div>
        </div>
      </section>

      <section class="card">
        <div class="lbl">KONTROL KEYBOARD (WASD / PANAH + KLAKSON + SPEED)</div>
        <div class="wasd">
          <div></div>
          <button type="button" class="keycap" data-code="KeyW" data-alt="ArrowUp"><span class="k-let">W / &uarr;</span><span class="k-hint">Maju ('F')</span></button>
          <div></div>
          <button type="button" class="keycap" data-code="KeyA" data-alt="ArrowLeft"><span class="k-let">A / &larr;</span><span class="k-hint">Kiri ('L')</span></button>
          <button type="button" class="keycap" data-code="KeyS" data-alt="ArrowDown"><span class="k-let">S / &darr;</span><span class="k-hint">Mundur ('B')</span></button>
          <button type="button" class="keycap" data-code="KeyD" data-alt="ArrowRight"><span class="k-let">D / &rarr;</span><span class="k-hint">Kanan ('R')</span></button>
        </div>
        <button type="button" class="keycap horn" id="btn-horn"><span class="k-let">SPACE</span><span class="k-hint">Klakson "Tett Tett" ('Y')</span></button>

        <div class="speed-box">
          <div class="speed-row">
            <span>Kecepatan Maks (Tombol 1–5)</span>
            <strong id="spd-lbl">200 / 255</strong>
          </div>
          <input type="range" id="spd-slider" min="100" max="255" value="200" />
        </div>

        <div class="legend">
          <span data-combo="G"><strong>W+A</strong> = Maju Kiri ('G')</span>
          <span data-combo="H"><strong>W+D</strong> = Maju Kanan ('H')</span>
          <span data-combo="I"><strong>S+A</strong> = Mundur Kiri ('I')</span>
          <span data-combo="J"><strong>S+D</strong> = Mundur Kanan ('J')</span>
        </div>
      </section>

      <section class="card log-card">
        <div class="log-hdr">
          <span class="lbl"><span class="live-dot" aria-hidden="true"></span>LOG PERINTAH &amp; KONEKSI</span>
          <button type="button" class="btn-clr" id="btn-clr">Bersihkan</button>
        </div>
        <ul class="log" id="log"></ul>
      </section>
    </main>
  </div>

  <script>
    (() => {
      "use strict";
      const CTRL = new Set(["KeyW", "KeyA", "KeyS", "KeyD", "ArrowUp", "ArrowLeft", "ArrowDown", "ArrowRight"]);
      const HORN = new Set(["Space", "KeyY"]);
      const SPEED_PRESETS = { Digit1: 120, Digit2: 155, Digit3: 190, Digit4: 225, Digit5: 255 };
      const MAP = {
        F: { k: "W / ↑", t: "Maju Lurus", d: "Roda Kiri Maju + Roda Kanan Maju" },
        B: { k: "S / ↓", t: "Mundur Lurus", d: "Roda Kiri Mundur + Roda Kanan Mundur" },
        L: { k: "A / ←", t: "Putar Kiri", d: "Roda Kiri Mundur + Roda Kanan Maju" },
        R: { k: "D / →", t: "Putar Kanan", d: "Roda Kiri Maju + Roda Kanan Mundur" },
        G: { k: "Maju + Kiri", t: "Maju Kiri", d: "Roda Kiri Stop + Roda Kanan Maju" },
        H: { k: "Maju + Kanan", t: "Maju Kanan", d: "Roda Kiri Maju + Roda Kanan Stop" },
        I: { k: "Mundur + Kiri", t: "Mundur Kiri", d: "Roda Kiri Stop + Roda Kanan Mundur" },
        J: { k: "Mundur + Kanan", t: "Mundur Kanan", d: "Roda Kiri Mundur + Roda Kanan Stop" },
        S: { k: "IDLE", t: "Berhenti (Stop)", d: "Tekan WASD / Panah untuk jalan | Space klakson | U sensor | 1-5 speed" },
      };

      const pressed = new Set();
      let lastCmd = "S";
      let ultrasonicEnabled = true;
      let ws = null;
      let reconnectTimer = null;
      let manualDisconnect = false;

      const hostInput = document.getElementById("ws-host");
      const dot = document.getElementById("dot");
      const sigBars = document.getElementById("sig-bars");
      const pill = document.getElementById("pill");
      const btnConn = document.getElementById("btn-conn");
      const banner = document.getElementById("banner");
      const bKeys = document.getElementById("b-keys");
      const bTitle = document.getElementById("b-title");
      const bDetail = document.getElementById("b-detail");
      const bCmd = document.getElementById("b-cmd");
      const tDist = document.getElementById("t-dist");
      const tBrake = document.getElementById("t-brake");
      const tSpd = document.getElementById("t-spd");
      const tAck = document.getElementById("t-ack");
      const barDist = document.getElementById("bar-dist");
      const barSpd = document.getElementById("bar-spd");
      const btnUltra = document.getElementById("btn-ultra");
      const spdSlider = document.getElementById("spd-slider");
      const spdLbl = document.getElementById("spd-lbl");
      const hornBtn = document.getElementById("btn-horn");
      const logEl = document.getElementById("log");
      const keyEls = new Map();
      document.querySelectorAll(".keycap[data-code]").forEach((el) => keyEls.set(el.dataset.code, el));
      const comboEls = document.querySelectorAll(".legend span[data-combo]");

      if (location.hostname && location.hostname !== "localhost" && location.hostname !== "127.0.0.1") {
        hostInput.value = location.hostname;
      }

      function ts() {
        const d = new Date();
        return `${String(d.getHours()).padStart(2, "0")}:${String(d.getMinutes()).padStart(2, "0")}:${String(d.getSeconds()).padStart(2, "0")}.${String(d.getMilliseconds()).padStart(3, "0")}`;
      }

      function addLog(cls, msg) {
        const li = document.createElement("li");
        li.className = `t-${cls}`;
        const s1 = document.createElement("span");
        s1.textContent = msg;
        const s2 = document.createElement("span");
        s2.className = "l-time";
        s2.textContent = ts();
        li.append(s1, s2);
        logEl.prepend(li);
        while (logEl.children.length > 50) logEl.removeChild(logEl.lastElementChild);
      }

      function setConnUI(on, text) {
        dot.classList.toggle("on", on);
        sigBars.classList.toggle("on", on);
        pill.classList.toggle("on", on);
        pill.textContent = text;
        btnConn.classList.toggle("on", on);
        btnConn.textContent = on ? "Putuskan" : "Hubungkan";
        if (!on) {
          tDist.textContent = "-- cm";
          tBrake.textContent = "STANDBY";
          tBrake.className = "tel-val alert-ok";
          tAck.textContent = "--";
          barDist.style.width = "0%";
          barDist.className = "tel-fill";
        }
      }

      function updateDistBar(dist, ultraOn, brake) {
        if (!ultraOn) {
          barDist.style.width = "0%";
          barDist.className = "tel-fill";
          return;
        }
        const pct = dist > 0 ? Math.max(10, Math.min(100, Math.round((dist / 80) * 100))) : 100;
        barDist.style.width = `${pct}%`;
        barDist.className = `tel-fill ${brake ? "danger" : (dist > 0 && dist <= 30 ? "warn" : "")}`;
      }

      function updateSpeedBar(spd) {
        const pct = Math.max(12, Math.min(100, Math.round(((Number(spd) - 100) / 155) * 100)));
        barSpd.style.width = `${pct}%`;
      }

      function syncUltrasonicUI(enabled) {
        ultrasonicEnabled = enabled;
        btnUltra.classList.toggle("off", !enabled);
        btnUltra.textContent = `Sensor Ultrasonik: ${enabled ? "ON" : "OFF"} [U]`;
        if (!enabled) {
          tDist.textContent = "NONAKTIF";
          tBrake.textContent = "NONAKTIF";
          tBrake.className = "tel-val alert-off";
          updateDistBar(0, false, false);
        }
      }

      function toggleUltrasonic() {
        const next = !ultrasonicEnabled;
        syncUltrasonicUI(next);
        sendWS(next ? "U1" : "U0");
        addLog("SYS", `[SENSOR] -> '${next ? "U1" : "U0"}' (Ultrasonik ${next ? "ON" : "OFF"})`);
        btnUltra.blur();
      }

      function sendWS(msg) {
        if (ws && ws.readyState === WebSocket.OPEN) ws.send(msg);
      }

      function connectWS() {
        if (ws && (ws.readyState === WebSocket.OPEN || ws.readyState === WebSocket.CONNECTING)) return;
        clearTimeout(reconnectTimer);
        manualDisconnect = false;
        const host = hostInput.value.trim() || "192.168.4.1";
        setConnUI(false, "Menghubungkan...");

        try {
          ws = new WebSocket(`ws://${host}:81/`);
        } catch (err) {
          setConnUI(false, "Gagal");
          return;
        }

        ws.onopen = () => {
          setConnUI(true, `Terhubung (${host})`);
          addLog("SYS", `WebSocket terhubung ke ${host}:81`);
          sendWS(`V${spdSlider.value}`);
          sendWS("S");
        };

        ws.onmessage = (ev) => {
          const line = String(ev.data || "").trim();
          if (!line.startsWith("T:")) return;
          const p = line.slice(2).split(",");
          if (p.length < 4) return;
          const dist = Number(p[0]);
          const brake = p[2] === "1";
          const ultraOn = p.length >= 5 ? p[4] !== "0" : ultrasonicEnabled;
          syncUltrasonicUI(ultraOn);
          if (ultraOn) {
            tDist.textContent = dist > 0 ? `${dist} cm` : "Jauh / Aman";
            tBrake.textContent = brake ? "AKTIF (<= 17 cm)" : "AMAN";
            tBrake.className = `tel-val ${brake ? "alert-on" : "alert-ok"}`;
            updateDistBar(dist, true, brake);
          }
          tSpd.textContent = `${p[1]} / 255`;
          updateSpeedBar(p[1]);
          const nextAck = `'${p[3]}'`;
          if (tAck.textContent !== nextAck) {
            tAck.textContent = nextAck;
            tAck.classList.remove("flash");
            void tAck.offsetWidth;
            tAck.classList.add("flash");
          }
        };

        ws.onclose = () => {
          setConnUI(false, "Terputus");
          ws = null;
          if (!manualDisconnect) {
            reconnectTimer = setTimeout(connectWS, 1500);
          }
        };
      }

      function disconnectWS() {
        manualDisconnect = true;
        clearTimeout(reconnectTimer);
        releaseAll();
        if (ws) {
          sendWS("S");
          ws.close();
          ws = null;
        }
        setConnUI(false, "Terputus");
        addLog("SYS", "Koneksi WebSocket diputus.");
      }

      function resolveCmd() {
        const up = pressed.has("KeyW") || pressed.has("ArrowUp");
        const down = pressed.has("KeyS") || pressed.has("ArrowDown");
        const left = pressed.has("KeyA") || pressed.has("ArrowLeft");
        const right = pressed.has("KeyD") || pressed.has("ArrowRight");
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

      function updateState() {
        keyEls.forEach((el, c) => {
          const alt = el.dataset.alt;
          el.classList.toggle("active", pressed.has(c) || (alt && pressed.has(alt)));
        });
        const cmd = resolveCmd();
        if (cmd === lastCmd) return;
        lastCmd = cmd;
        comboEls.forEach((el) => el.classList.toggle("on", el.dataset.combo === cmd));
        const m = MAP[cmd];
        banner.dataset.state = cmd;
        bKeys.textContent = m.k;
        bTitle.textContent = m.t;
        bDetail.textContent = m.d;
        bCmd.textContent = `'${cmd}'`;
        sendWS(cmd);
        addLog(cmd, `[${m.k}] -> '${cmd}' (${m.t})`);
      }

      function setSpeed(val) {
        const clamped = Math.max(100, Math.min(255, Number(val)));
        spdSlider.value = String(clamped);
        spdLbl.textContent = `${clamped} / 255`;
        tSpd.textContent = `${clamped} / 255`;
        updateSpeedBar(clamped);
        sendWS(`V${clamped}`);
      }

      function triggerHorn() {
        hornBtn.classList.add("active");
        sendWS("Y");
        addLog("Y", "[KLAKSON] -> 'Y' (Tett Tett)");
        setTimeout(() => hornBtn.classList.remove("active"), 160);
      }

      function releaseAll() {
        if (pressed.size === 0 && lastCmd === "S") return;
        pressed.clear();
        updateState();
      }

      window.addEventListener("keydown", (e) => {
        if (e.target.tagName === "INPUT" && e.target.type !== "range") return;
        if (e.code in SPEED_PRESETS) {
          e.preventDefault();
          if (!e.repeat) {
            setSpeed(SPEED_PRESETS[e.code]);
            addLog("SYS", `Speed preset -> ${SPEED_PRESETS[e.code]}/255`);
          }
          return;
        }
        if (HORN.has(e.code)) {
          e.preventDefault();
          if (!e.repeat) triggerHorn();
          return;
        }
        if (e.code === "KeyU") {
          e.preventDefault();
          if (!e.repeat) toggleUltrasonic();
          return;
        }
        if (!CTRL.has(e.code)) return;
        if (e.target === spdSlider) spdSlider.blur();
        e.preventDefault();
        if (e.repeat) return;
        if (!pressed.has(e.code)) {
          pressed.add(e.code);
          updateState();
        }
      });

      window.addEventListener("keyup", (e) => {
        if (!CTRL.has(e.code)) return;
        if (e.target === spdSlider) spdSlider.blur();
        e.preventDefault();
        if (pressed.delete(e.code)) updateState();
      });

      window.addEventListener("blur", releaseAll);
      window.addEventListener("beforeunload", releaseAll);
      document.addEventListener("visibilitychange", () => { if (document.hidden) releaseAll(); });

      keyEls.forEach((el, code) => {
        const down = (e) => { e.preventDefault(); if (!pressed.has(code)) { pressed.add(code); updateState(); } };
        const up = () => { if (pressed.delete(code)) updateState(); };
        el.addEventListener("pointerdown", down);
        el.addEventListener("pointerup", up);
        el.addEventListener("pointerleave", up);
        el.addEventListener("pointercancel", up);
      });

      hornBtn.addEventListener("pointerdown", (e) => { e.preventDefault(); triggerHorn(); });
      btnUltra.addEventListener("click", toggleUltrasonic);
      spdSlider.addEventListener("input", () => setSpeed(spdSlider.value));
      spdSlider.addEventListener("change", () => spdSlider.blur());
      spdSlider.addEventListener("pointerup", () => spdSlider.blur());
      btnConn.addEventListener("click", () => (ws ? disconnectWS() : connectWS()));
      document.getElementById("btn-clr").addEventListener("click", () => { logEl.innerHTML = ""; });

      function initStarfield() {
        const canvas = document.getElementById("bg-stars");
        if (!canvas) return;
        const ctx = canvas.getContext("2d");
        if (!ctx) return;

        const reduceMotion = window.matchMedia("(prefers-reduced-motion: reduce)").matches;
        const colors = ["#e2e8f0", "#22d3ee", "#34d399"];
        let w = 0, h = 0, stars = [], meteor = null, nextMeteorAt = performance.now() + 2500;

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
              if (s.y < -4) { s.y = h + 4; s.x = Math.random() * w; }
              if (s.x > w + 4) { s.x = -4; }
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
              meteor.x, meteor.y,
              meteor.x - meteor.vx * 7, meteor.y - meteor.vy * 7
            );
            grad.addColorStop(0, `rgba(34,211,238,${0.85 * p})`);
            grad.addColorStop(1, "rgba(34,211,238,0)");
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
          if (!document.hidden && !reduceMotion) requestAnimationFrame(drawFrame);
        });
        requestAnimationFrame(drawFrame);
      }

      initStarfield();
      connectWS();
    })();
  </script>
</body>
</html>
)rawliteral";

// Nep-API voor de live demo op GitHub Pages. Simuleert een P1 meter (3 fasen, zonnepanelen,
// gas) zodat de echte webinterface zonder ESP te bekijken is. Wordt door build_demo.py
// in de pagina gezet; de firmware gebruikt dit bestand niet.
(function () {
  'use strict';
  const VERSION = '__VERSION__';
  const D0 = Date.UTC(2000, 0, 1), HOUR = 3600e3, START = Date.now();
  const VIEWS = ['/', '/info', '/settings', '/files', '/update'];

  // --- tijd van de meter (Nederland) ---
  function meterTime(d) {
    const o = {};
    new Intl.DateTimeFormat('en-GB', { timeZone: 'Europe/Amsterdam', year: '2-digit', month: '2-digit', day: '2-digit',
      hour: '2-digit', minute: '2-digit', second: '2-digit', hourCycle: 'h23' }).formatToParts(d).forEach(p => o[p.type] = p.value);
    const y = +o.year, mo = +o.month, da = +o.day, h = +o.hour, mi = +o.minute, s = +o.second;
    const off = Math.round((Date.UTC(2000 + y, mo - 1, da, h, mi, s) - Math.floor(d.getTime() / 1000) * 1000) / HOUR);
    const day = Math.round((Date.UTC(2000 + y, mo - 1, da) - D0) / 864e5);
    const p2 = x => String(x).padStart(2, '0');
    return { day, h, mi, s, month: y * 12 + mo - 1, ts: p2(y) + p2(mo) + p2(da) + p2(h) + p2(mi) + p2(s) + (off == 2 ? 'S' : 'W') };
  }
  const monthOfDay = day => { const d = new Date(D0 + day * 864e5); return (d.getUTCFullYear() - 2000) * 12 + d.getUTCMonth(); };
  const firstDayOfMonth = m => Math.round((Date.UTC(2000 + Math.floor(m / 12), m % 12, 1) - D0) / 864e5);

  // --- verbruiksprofiel per uur (Wh, Wh, dm3), herhaalbaar ---
  const rnd = (k, salt) => { const x = Math.sin(k * 12.9898 + salt * 78.233) * 43758.5453; return x - Math.floor(x); };
  function hourUse(k) {
    const h = k % 24, day = Math.floor(k / 24), mon = monthOfDay(day) % 12, wknd = (day + 6) % 7 >= 5;
    let use = 160 + rnd(k, 1) * 220 + (h >= 17 && h <= 21 ? 650 : 0) + (h == 7 || h == 8 ? 320 : 0) + (wknd && h >= 10 && h <= 16 ? 250 : 0);
    if (rnd(day, 2) > 0.8 && h >= 18 && h <= 22) use += 1800;                      // laadpaal of wasdroger
    const sf = [0.12, 0.25, 0.5, 0.8, 1, 1.05, 1, 0.9, 0.62, 0.38, 0.18, 0.1][mon];
    const cloud = 0.35 + 0.65 * rnd(day, 3);
    const sun = h >= 6 && h <= 20 ? Math.max(0, Math.cos((h + 0.5 - 13.5) / 7.5 * Math.PI / 2)) : 0;
    const solar = 3600 * sf * cloud * sun * sun;
    const imp = Math.round(Math.max(use * 0.08, use - solar));
    const exp = Math.round(Math.max(0, solar - use));
    const wf = [1, 0.9, 0.7, 0.45, 0.2, 0.08, 0.05, 0.05, 0.15, 0.4, 0.7, 0.95][mon];
    const gas = Math.round((h >= 6 && h <= 9 ? 260 : h >= 17 && h <= 22 ? 190 : 45) * wf * (0.7 + 0.6 * rnd(k, 4)) + (h == 7 ? 60 : 4));
    return [imp, exp, gas];
  }

  // --- meterstanden aan het begin van elk uur, 400 dagen terug ---
  const t0 = meterTime(new Date());
  const K1 = t0.day * 24 + t0.h + 48, K0 = K1 - 400 * 24;
  const cum = [];
  let c = [17842115, 12266840, 2981440];
  for (let k = K0; k <= K1; k++) { cum.push(c.slice()); const u = hourUse(k); c = [c[0] + u[0], c[1] + u[1], c[2] + u[2]]; }
  const at = k => cum[Math.max(0, Math.min(cum.length - 1, k - K0))];

  function state() {
    const t = meterTime(new Date()), k = t.day * 24 + t.h, f = (t.mi * 60 + t.s) / 3600, a = at(k), u = hourUse(k);
    return { t, k, imp: Math.round(a[0] + u[0] * f), exp: Math.round(a[1] + u[1] * f), gas: Math.round(a[2] + u[2] * f), u };
  }

  // --- antwoorden ---
  function live() {
    const s = state(), sec = Math.floor(Date.now() / 1000), wob = 0.75 + 0.5 * rnd(sec, 5);
    const net = (s.u[0] - s.u[1]) * wob, p = Math.round(Math.max(0, net)), r = Math.round(Math.max(0, -net));
    const low = s.t.h >= 23 || s.t.h < 7 || (s.t.day + 6) % 7 >= 5;
    const share = [0.18, 0.55, 0.27];
    const ph = share.map((x, i) => { const v = 229000 + Math.round(rnd(sec, 6 + i) * 4) * 1000;
      return [Math.round(p * x), Math.round(r * x), Math.round((p + r) * x / 230) * 1000, v]; });
    return { age: 400 + Math.round(rnd(sec, 9) * 500), ok: 48210 + Math.floor((Date.now() - START) / 1000), crc: 1, mqtt: true, safe: false,
      interval: 1000, ts: s.t.ts, tarif: low ? 1 : 2, p, r,
      t1: Math.round(s.imp * 0.56), t2: s.imp - Math.round(s.imp * 0.56), r1: Math.round(s.exp * 0.31), r2: s.exp - Math.round(s.exp * 0.31),
      gas: s.gas, ph, ev: [7, 3, 0, 2], ol: 25, oa: 0, om: Math.max(...ph.map(x => x[2])), oph: 2, cl: 0, ca: 0 };
  }

  function history() {
    const s = state(), d = s.t.day, today = at(d * 24), yday = at((d - 1) * 24), hours = [];
    for (let k = s.k - 24; k <= s.k; k++) { const a = at(k); hours.push([k, a[0], a[1], a[2]]); }
    return { now: { day: d, hour: s.t.h, min: s.t.mi, imp: s.imp, exp: s.exp, gas: s.gas },
      today: { day: d, from: 0, imp: today[0], exp: today[1], gas: today[2] },
      yday: { day: d - 1, from: 0, imp: today[0] - yday[0], exp: today[1] - yday[1], gas: today[2] - yday[2] }, hours };
  }

  function historyLong() {
    const s = state(), days = [], months = [];
    for (let d = s.t.day - 31; d <= s.t.day; d++) { const a = at(d * 24); days.push([d, a[0], a[1], a[2], 0]); }
    for (let m = s.t.month - 12; m <= s.t.month; m++) { const a = at(firstDayOfMonth(m) * 24); months.push([m, a[0], a[1], a[2], 0]); }
    return { days, months };
  }

  function csv() {
    const L = historyLong(), s = state(), k = v => (v / 1000).toFixed(3);
    let out = 'period,date,usage_kwh,return_kwh,net_kwh,gas_m3,complete\n';
    const row = (kind, label, a, b, done) => out += `${kind},${label},${k(b[1] - a[1])},${k(b[2] - a[2])},${k((b[1] - a[1]) - (b[2] - a[2]))},${k(b[3] - a[3])},${done ? 1 : 0}\n`;
    const cur = [0, s.imp, s.exp, s.gas];
    L.days.forEach((a, i) => { const dt = new Date(D0 + a[0] * 864e5).toISOString().slice(0, 10); row('day', dt, a, L.days[i + 1] || cur, !!L.days[i + 1]); });
    L.months.forEach((a, i) => { const m = a[0]; row('month', `${2000 + Math.floor(m / 12)}-${String(m % 12 + 1).padStart(2, '0')}`, a, L.months[i + 1] || cur, !!L.months[i + 1]); });
    return out;
  }

  const SETTINGS = { overload_a: 25, capacity_w: 0, interval: 1, ha_discovery: true, dsmr_port: false, dsmr_port_nr: 8088, mqtt_host: '192.168.1.10', mqtt_port: '1883',
    mqtt_user: 'p1', mqtt_pass_set: true, web_pass_set: true, web_user: 'admin', json_topic: false, hw_api: true,
    device_name: 'p1meter-demo', mqtt_topic: 'homeassistant/sensor/p1meter-demo' };

  function info() {
    const s = state(), up = 3 * 86400 + 7 * 3600 + Math.floor((Date.now() - START) / 1000) + 1312, l = live();
    return { version: VERSION, chip: 'ESP8266', hostname: SETTINGS.device_name, ha_device_id: 'p1meter-3a9c51', uptime: up,
      reset_reason: 'Software/System restart', chip_id: '3A9C51', cpu_mhz: 80, flash_size: 4194304, flash_config: 4194304,
      sketch_size: 547000, sketch_free: 1550000, heap_free: 23400 + Math.round(rnd(up, 10) * 600), heap_max_block: 23100, heap_frag: 1,
      core: '3.1.2', sdk: '2.2.2-dev(38a443e)', fs_total: 2072576, fs_used: 61440, ssid: 'HomeWiFi', bssid: '02:00:00:00:00:01',
      rssi: -52 - Math.round(rnd(up, 11) * 4), channel: 6, ip: '192.168.1.50', gateway: '192.168.1.1', dns: '192.168.1.1',
      mac: '02:00:00:3A:9C:51', mqtt_host: SETTINGS.mqtt_host, mqtt_port: SETTINGS.mqtt_port, mqtt_topic: SETTINGS.mqtt_topic,
      mqtt_connected: true, mqtt_state: 0, mqtt_publishes: 281000 + up * 5, mqtt_failures: 0, mqtt_reconnects: 1,
      last_publish_age: 300, last_publish_count: 6, wifi_reconnects: 0, telegrams_ok: l.ok, crc_errors: 1, telegram_starts: l.ok + 1,
      telegram_ends: l.ok + 1, meter_skipped: Math.round(l.ok * 0.1), interval_min: 1098, interval_max: 1141, last_telegram_age: l.age,
      max_loop_us: 45900, interval: 1000, safe_mode: false, crash_count: 0, crashed_this_boot: false, last_crash: null,
      boot_reason: 'Software/System restart', ha_discovery: true, dsmr_port: false, dsmr_port_nr: 8088, dsmr_clients: 0, capacity: false,
      json_topic: false, hw_api: true, latest_ha: '', dsmr_version: '50', meter_time: s.t.ts,
      meter_id: '4530303034303031353934363537313136', gas_id: '4730303139333430333231313232313137', gas_channel: 1,
      overload_limit: 25, overload_active: false, overload_count: 0, overload_last: '', capacity_limit_w: 0, capacity_active: false, capacity_count: 0, capacity_last: '',
      power_failures_seen: true, power_failures: [['261114031522W', 312], ['250623141005S', 5400], ['240102093012W', 61]] };
  }

  const RAW = () => { const l = live(), kw = v => (v / 1000).toFixed(3).padStart(6, '0'), kwh = v => (v / 1000).toFixed(3).padStart(10, '0');
    return `/Ene5\\XS210 ESMR 5.0\r\n\r\n1-3:0.2.8(50)\r\n0-0:1.0.0(${l.ts})\r\n0-0:96.1.1(4530303034303031353934363537313136)\r\n` +
      `1-0:1.8.1(${kwh(l.t1)}*kWh)\r\n1-0:1.8.2(${kwh(l.t2)}*kWh)\r\n1-0:2.8.1(${kwh(l.r1)}*kWh)\r\n1-0:2.8.2(${kwh(l.r2)}*kWh)\r\n` +
      `0-0:96.14.0(000${l.tarif})\r\n1-0:1.7.0(${kw(l.p)}*kW)\r\n1-0:2.7.0(${kw(l.r)}*kW)\r\n0-0:96.7.21(00007)\r\n0-0:96.7.9(00003)\r\n` +
      `0-1:24.1.0(003)\r\n0-1:96.1.0(4730303139333430333231313232313137)\r\n0-1:24.2.1(${l.ts.slice(0, 10)}00${l.ts.slice(-1)})(${kwh(l.gas).slice(1)}*m3)\r\n!1A2B\r\n`; };

  const json = (o, st) => new Response(JSON.stringify(o), { status: st || 200, headers: { 'content-type': 'application/json' } });
  const text = (t, type) => new Response(t, { status: 200, headers: { 'content-type': type || 'text/plain' } });
  const ROUTES = {
    '/version': () => text(VERSION),
    '/api/live': () => json(live()),
    '/api/info': () => json(info()),
    '/api/history': () => json(history()),
    '/api/history/long': () => json(historyLong()),
    '/api/history.csv': () => text(csv(), 'text/csv'),
    '/api/settings': m => json(m == 'POST' ? { ok: true, restart: false } : SETTINGS),
    '/update/check': () => json({ success: true, current: VERSION, repo: 'wpbezemer/esp8266_p1meter', platform: 'esp8266', auth: true, latest_ha: '', free_heap: 23400 }),
    '/api/fs/list': () => json({ total: 2072576, used: 61440, files: [{ name: '/history.bin', size: 452 }, { name: '/hist-days.bin', size: 640 }, { name: '/hist-months.bin', size: 260 }, { name: '/latest_telegram.json', size: 2311 }] }),
    '/api/raw': () => text(RAW()),
    '/telegram': () => json({ demo: true, note: 'In the demo the telegram JSON is simulated.', live: live() }),
    '/restart': () => text('Demo: no restart'),
    '/api/reset': () => json({ ok: false, error: 'Niet beschikbaar in de demo' }, 400),
    '/api/fs/delete': () => json({ ok: true }),
  };

  const realFetch = window.fetch.bind(window);
  window.fetch = function (u, o) {
    const url = new URL(typeof u == 'string' ? u : u.url, location.href);
    const route = url.origin == location.origin && ROUTES[url.pathname];
    if (!route) return realFetch(u, o);
    const m = (o && o.method || 'GET').toUpperCase();
    return new Promise(res => setTimeout(() => res(route(m)), 40 + Math.random() * 60));
  };

  // Uploads (firmware, bestanden) doen in de demo niets
  const RealXHR = window.XMLHttpRequest;
  window.XMLHttpRequest = function () {
    const x = new RealXHR(); let demo = false;
    const open = x.open.bind(x);
    x.open = function (m, url) { demo = new URL(url, location.href).origin == location.origin; return open(m, url); };
    const send = x.send.bind(x);
    x.send = function (b) {
      if (!demo) return send(b);
      Object.defineProperty(x, 'status', { value: 400 });
      Object.defineProperty(x, 'responseText', { value: JSON.stringify({ error: LANGMSG() }) });
      setTimeout(() => x.onload && x.onload(), 300);
    };
    return x;
  };
  const LANGMSG = () => (window.LANG == 'en' ? 'Not available in the demo.' : 'Niet beschikbaar in de demo.');

  // Links binnen de pagina: via #, en JSON-links in een nieuw tabblad
  document.addEventListener('click', e => {
    const a = e.target.closest && e.target.closest('a[href^="/"]');
    if (!a || e.defaultPrevented) return;
    const href = a.getAttribute('href').split('?')[0];
    if (VIEWS.includes(href)) { e.preventDefault(); e.stopPropagation(); location.hash = href; return; }
    const route = ROUTES[href];
    if (route) {
      e.preventDefault(); e.stopPropagation();
      route('GET').blob().then(b => { const w = URL.createObjectURL(b); a.hasAttribute('download') ? Object.assign(document.createElement('a'), { href: w, download: 'p1meter-history.csv' }).click() : window.open(w, '_blank'); });
    }
  }, true);
})();

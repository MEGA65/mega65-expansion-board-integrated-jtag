/*
 * MEGA65 JTAG web settings: the cog in the write-grant bar and its dialog.
 *
 * This file is built into the firmware (see tools/embed_text.py) and served
 * at /settings.js. The firmware adds it to every index page, whether the page
 * comes from the built-in template or from WWW/ on the SD card, so the
 * settings work with any theme. A theme's own style.css can restyle the
 * classes below: these styles are inserted ahead of the page's stylesheets.
 *
 * On every page load it also offers the browser's local time to the Pico,
 * which decides whether to use it (NTP wins while in sync, and the browser
 * source can be turned off).
 */
(function () {
  'use strict';

  if (window.m65SettingsLoaded) return;
  window.m65SettingsLoaded = true;

  var CSS = [
    '.grant{align-items:center}',
    '.settings-cog{margin-left:auto;display:inline-flex;align-items:center;justify-content:center;width:36px;height:36px;padding:0;background:transparent;border:1px solid #273142;border-radius:50%;color:#9fb0c3;cursor:pointer}',
    '.settings-cog:hover,.settings-cog:focus-visible{color:#ffd34d;border-color:#ffd34d;outline:none}',
    '.settings-cog svg{transition:transform .3s ease}.settings-cog:hover svg{transform:rotate(45deg)}',
    '.settings-cog.floating{position:fixed;top:12px;right:12px;z-index:800;background:#121821}',
    '.settings-overlay{position:fixed;inset:0;z-index:900;display:flex;align-items:flex-start;justify-content:center;padding:8vh 16px 16px;background:rgba(2,4,8,.78)}',
    '.settings-overlay[hidden]{display:none}',
    '.settings-dialog{width:min(640px,100%);max-height:84vh;overflow:auto;background:#121821;border:1px solid #31415a;border-top:5px solid #ffd34d;box-shadow:0 18px 50px rgba(0,0,0,.6);color:#e8edf3;font-family:Arial,Helvetica,sans-serif}',
    '.settings-head{display:flex;align-items:center;justify-content:space-between;padding:12px 16px;border-bottom:1px solid #273142}',
    '.settings-head h2{margin:0;font-size:20px;color:#f6f8fb}',
    '.settings-close{width:32px;height:32px;padding:0;background:transparent;border:1px solid #273142;color:#e8edf3;font-size:22px;line-height:1;cursor:pointer}',
    '.settings-close:hover{border-color:#9fb0c3}',
    '.settings-body{display:flex;gap:16px;padding:16px}',
    '.settings-menu{display:flex;flex-direction:column;gap:6px;min-width:128px}',
    '.settings-menu-item{padding:9px 12px;background:#0d1219;border:1px solid #273142;color:#e8edf3;font:inherit;font-weight:700;letter-spacing:.04em;text-align:left;cursor:pointer}',
    '.settings-menu-item.active{border-color:#ffd34d;color:#ffd34d}',
    '.settings-section{flex:1;min-width:0}',
    '.settings-section h3{margin:0 0 12px;font-size:17px;color:#f6f8fb}',
    '.settings-field{display:block;margin-bottom:14px}',
    '.settings-label{display:block;margin-bottom:5px;color:#9fb0c3;font-size:13px}',
    '.settings-now{font-family:Menlo,Consolas,monospace;font-size:20px;color:#f6f8fb}',
    '.settings-detail,.settings-hint{display:block;margin-top:4px;color:#9fb0c3;font-size:12px}',
    '.settings-field select,.settings-field input{box-sizing:border-box;width:100%;padding:8px 10px;background:#0d1219;border:1px solid #31415a;color:#e8edf3;font:inherit}',
    '.settings-field select+input{margin-top:6px}',
    '.settings-field select:focus,.settings-field input:focus{border-color:#ffd34d;outline:none}',
    '.settings-actions{display:flex;flex-wrap:wrap;gap:10px}',
    '.settings-actions button{padding:8px 14px;background:#0d1219;border:1px solid #31415a;color:#e8edf3;font:inherit;cursor:pointer}',
    '.settings-actions button:hover{border-color:#9fb0c3}',
    '.settings-actions .settings-primary{border-color:#2fa35b;background:#13281b;color:#7ee2a2;font-weight:700}',
    '.settings-message{min-height:20px;margin-top:12px;color:#7ee2a2;font-size:13px}',
    '.settings-message.error{color:#ff8a8a}',
    '.settings-section[hidden]{display:none}',
    '.fw-running{font-family:Menlo,Consolas,monospace;font-size:15px;color:#f6f8fb;overflow-wrap:anywhere}',
    '.fw-warning{margin:0 0 14px;padding:10px 12px;border:1px solid #8a6d1d;background:#2a2410;color:#ffd34d;font-size:13px}',
    '.fw-list{width:100%;border-collapse:collapse;font-size:13px}',
    '.fw-list td{padding:7px 6px;border-top:1px solid #273142;vertical-align:middle}',
    '.fw-list td.fw-name{overflow-wrap:anywhere;color:#f6f8fb}',
    '.fw-meta{display:block;margin-top:2px;color:#9fb0c3;font-size:12px}',
    '.fw-list td.fw-actions{text-align:right;white-space:nowrap}',
    '.fw-list button{padding:5px 10px;margin-left:6px;background:#0d1219;border:1px solid #31415a;color:#e8edf3;font:inherit;cursor:pointer}',
    '.fw-list button:hover{border-color:#9fb0c3}',
    '.fw-list button.fw-install{border-color:#2fa35b;color:#7ee2a2}',
    '.fw-list button.fw-delete{color:#ff8a8a}',
    '.fw-list button:disabled{opacity:.45;cursor:default}',
    '.fw-empty{color:#9fb0c3;font-size:13px}',
    '.fw-build{display:block;margin-top:2px;color:#9fb0c3;font-family:Menlo,Consolas,monospace;font-size:12px}',
    '.fw-tag{display:inline-block;white-space:nowrap;margin-left:6px;padding:0 6px;border:1px solid #2fa35b;color:#7ee2a2;font-family:Arial,Helvetica,sans-serif;font-size:11px;line-height:16px;vertical-align:1px}',
    '.fw-confirm{margin-top:12px;padding:12px;border:1px solid #ffd34d;background:#1c1a10}',
    '.fw-confirm p{margin:0 0 10px;font-size:13px;color:#e8edf3}',
    '.fw-upload{display:flex;flex-wrap:wrap;gap:10px;align-items:center}',
    '.fw-upload button{padding:8px 14px;border:1px solid #2fa35b;background:#13281b;color:#7ee2a2;font:inherit;font-weight:700;cursor:pointer}',
    '.fw-upload button:disabled{opacity:.45;cursor:default}',
    '.fw-upload input[type=file]{flex:1;min-width:180px;color:#9fb0c3;font:inherit;font-size:13px}',
    '.fw-progress{width:100%;height:6px;margin-top:8px;background:#0d1219;border:1px solid #273142}',
    '.fw-progress>div{height:100%;width:0;background:#2fa35b;transition:width .2s}',

    '@media (max-width:560px){.settings-body{flex-direction:column}.settings-menu{flex-direction:row}}'
  ].join('\n');

  var GEAR_SVG =
    '<svg viewBox="0 0 24 24" width="22" height="22" aria-hidden="true" focusable="false">' +
    '<path fill="currentColor" d="M19.4 13a7.6 7.6 0 0 0 0-2l2.1-1.6a.5.5 0 0 0 .1-.6l-2-3.5a.5.5 0 0 0-.6-.2l-2.5 1' +
    'a7.4 7.4 0 0 0-1.7-1l-.4-2.6a.5.5 0 0 0-.5-.5h-4a.5.5 0 0 0-.5.4l-.4 2.7a7.4 7.4 0 0 0-1.7 1l-2.5-1' +
    'a.5.5 0 0 0-.6.2l-2 3.5a.5.5 0 0 0 .1.6L4.6 11a7.6 7.6 0 0 0 0 2l-2.1 1.6a.5.5 0 0 0-.1.6l2 3.5' +
    'a.5.5 0 0 0 .6.2l2.5-1a7.4 7.4 0 0 0 1.7 1l.4 2.6a.5.5 0 0 0 .5.5h4a.5.5 0 0 0 .5-.4l.4-2.7' +
    'a7.4 7.4 0 0 0 1.7-1l2.5 1a.5.5 0 0 0 .6-.2l2-3.5a.5.5 0 0 0-.1-.6zM12 15.5a3.5 3.5 0 1 1 0-7 3.5 3.5 0 0 1 0 7z"/></svg>';

  var SYNC_CHOICES = [
    { value: 'all', label: 'All sources (NTP, browser, host)' },
    { value: 'ntp', label: 'NTP only' },
    { value: 'browser', label: 'Browser only' },
    { value: 'host', label: 'Host only (e.g. MEGA65 Commander)' },
    { value: 'none', label: 'Disabled' }
  ];

  var SOURCE_NAMES = {
    none: 'not set yet (power-on default)',
    ntp: 'NTP',
    browser: 'a web browser',
    host: 'a host program',
    manual: 'AT+CLOCK',
    retained: 'the clock before the last restart'
  };

  var NTP_STATES = {
    off: 'off',
    waiting: 'waiting for the server',
    synced: 'in sync',
    unsupported: 'not available on this board'
  };

  var CUSTOM_TZ = '__custom__';
  var clockTimer = null;

  function pad2(n) {
    return (n < 10 ? '0' : '') + n;
  }

  function localTimeText(d) {
    return d.getFullYear() + '-' + pad2(d.getMonth() + 1) + '-' + pad2(d.getDate()) + ' ' +
      pad2(d.getHours()) + ':' + pad2(d.getMinutes()) + ':' + pad2(d.getSeconds());
  }

  function queryString(params) {
    var parts = [];
    for (var key in params) {
      if (Object.prototype.hasOwnProperty.call(params, key)) {
        parts.push(encodeURIComponent(key) + '=' + encodeURIComponent(params[key]));
      }
    }
    return parts.join('&');
  }

  function clockRequest(method, path, params) {
    var url = path + (params ? '?' + queryString(params) : '');
    return fetch(url, { method: method, cache: 'no-store', headers: { 'Accept': 'application/json' } })
      .then(function (response) {
        return response.text().then(function (text) {
          if (!response.ok) {
            var lines = text.split('\n');
            throw new Error(lines[1] || lines[0] || ('HTTP ' + response.status));
          }
          return JSON.parse(text);
        });
      });
  }

  function offerBrowserTime() {
    clockRequest('PUT', '/clock', { time: localTimeText(new Date()), source: 'browser' })
      .catch(function () { /* not allowed or busy: the Pico keeps its time */ });
  }

  function agoText(seconds) {
    if (seconds === null || seconds === undefined) return 'never';
    if (seconds < 60) return seconds + ' s ago';
    if (seconds < 3600) return Math.floor(seconds / 60) + ' min ago';
    if (seconds < 172800) return Math.floor(seconds / 3600) + ' h ago';
    return Math.floor(seconds / 86400) + ' days ago';
  }

  function el(tag, attrs, children) {
    var node = document.createElement(tag);
    if (attrs) {
      for (var key in attrs) {
        if (!Object.prototype.hasOwnProperty.call(attrs, key)) continue;
        if (key === 'text') node.textContent = attrs[key];
        else if (key === 'className') node.className = attrs[key];
        else node.setAttribute(key, attrs[key]);
      }
    }
    if (children) {
      for (var i = 0; i < children.length; i++) {
        if (children[i]) node.appendChild(children[i]);
      }
    }
    return node;
  }

  function injectStyles() {
    var style = document.createElement('style');
    style.id = 'm65SettingsStyles';
    style.textContent = CSS;
    var head = document.head || document.getElementsByTagName('head')[0];
    if (!head) {
      document.body.appendChild(style);
    } else {
      // First in <head>, so a theme's stylesheet can override these rules.
      head.insertBefore(style, head.firstChild);
    }
  }

  function addCogButton() {
    var button = el('button', {
      type: 'button',
      className: 'settings-cog',
      id: 'settingsButton',
      title: 'Settings',
      'aria-label': 'Settings',
      'aria-haspopup': 'dialog'
    });
    button.innerHTML = GEAR_SVG;
    var bar = document.querySelector('.grant');
    if (bar) {
      bar.appendChild(button);
    } else {
      button.className += ' floating';
      document.body.appendChild(button);
    }
    button.addEventListener('click', openSettings);
  }

  function ensureSettingsDialog() {
    var overlay = document.getElementById('settingsOverlay');
    if (overlay) return overlay;

    var menuTime = el('button', { type: 'button', className: 'settings-menu-item active', 'data-section': 'settingsTime', text: 'DATE/TIME' });
    var menuFirmware = el('button', { type: 'button', className: 'settings-menu-item', 'data-section': 'settingsFirmware', text: 'FIRMWARE' });
    var menu = el('nav', { className: 'settings-menu', 'aria-label': 'Settings sections' }, [menuTime, menuFirmware]);

    var syncSelect = el('select', { id: 'clockSync' });
    var ntpInput = el('input', { id: 'clockNtp', type: 'text', maxlength: '63', spellcheck: 'false', autocomplete: 'off', placeholder: 'pool.ntp.org' });
    var tzSelect = el('select', { id: 'clockTz' });
    var tzCustom = el('input', { id: 'clockTzCustom', type: 'text', maxlength: '63', spellcheck: 'false', autocomplete: 'off', placeholder: 'e.g. AEST-10AEDT,M10.1.0,M4.1.0/3', hidden: 'hidden' });

    var section = el('section', { className: 'settings-section', id: 'settingsTime' }, [
      el('h3', { text: 'Date/Time' }),
      el('div', { className: 'settings-field' }, [
        el('span', { className: 'settings-label', text: 'Pico time' }),
        el('div', { className: 'settings-now', id: 'clockNow', text: '…' }),
        el('div', { className: 'settings-detail', id: 'clockDetail' })
      ]),
      el('label', { className: 'settings-field', 'for': 'clockSync' }, [el('span', { className: 'settings-label', text: 'Set the time from' }), syncSelect]),
      el('label', { className: 'settings-field', 'for': 'clockNtp' }, [el('span', { className: 'settings-label', text: 'NTP server' }), ntpInput]),
      el('label', { className: 'settings-field', 'for': 'clockTz' }, [
        el('span', { className: 'settings-label', text: 'Region (for NTP)' }), tzSelect, tzCustom,
        el('span', { className: 'settings-hint', text: 'Browser and host times are already local, so the region only affects NTP.' })
      ]),
      el('div', { className: 'settings-actions' }, [
        el('button', { type: 'button', className: 'settings-primary', id: 'clockSave', text: 'Save' }),
        el('button', { type: 'button', id: 'clockSyncNow', text: 'Sync with NTP now' })
      ]),
      el('div', { className: 'settings-message', id: 'clockMessage', role: 'status', 'aria-live': 'polite' })
    ]);

    var closeButton = el('button', { type: 'button', className: 'settings-close', id: 'settingsClose', 'aria-label': 'Close settings', text: '×' });
    var dialog = el('div', { className: 'settings-dialog', role: 'dialog', 'aria-modal': 'true', 'aria-labelledby': 'settingsTitle' }, [
      el('div', { className: 'settings-head' }, [el('h2', { id: 'settingsTitle', text: 'Settings' }), closeButton]),
      el('div', { className: 'settings-body' }, [menu, section, buildFirmwareSection()])
    ]);
    overlay = el('div', { className: 'settings-overlay', id: 'settingsOverlay', hidden: 'hidden' }, [dialog]);
    document.body.appendChild(overlay);

    overlay.addEventListener('click', function (event) {
      if (event.target === overlay) closeSettings();
    });
    menuTime.addEventListener('click', function () { showSection('settingsTime'); });
    menuFirmware.addEventListener('click', function () { showSection('settingsFirmware'); });
    closeButton.addEventListener('click', closeSettings);
    overlay.addEventListener('keydown', function (event) {
      if (event.key === 'Escape') {
        closeSettings();
        event.preventDefault();
      }
      event.stopPropagation();   // keep the core-list keyboard shortcuts out of the dialog
    });
    tzSelect.addEventListener('change', function () {
      tzCustom.hidden = tzSelect.value !== CUSTOM_TZ;
      if (!tzCustom.hidden) tzCustom.focus();
    });
    document.getElementById('clockSave').addEventListener('click', saveClockSettings);
    document.getElementById('clockSyncNow').addEventListener('click', syncClockNow);
    return overlay;
  }

  function setClockMessage(text, isError) {
    var msg = document.getElementById('clockMessage');
    if (!msg) return;
    msg.textContent = text || '';
    msg.className = 'settings-message' + (isError ? ' error' : '');
  }

  function showClockStatus(clock) {
    var now = document.getElementById('clockNow');
    var detail = document.getElementById('clockDetail');
    if (now) now.textContent = clock.time_display || clock.time;
    if (detail) {
      var setBy = 'Set by ' + (SOURCE_NAMES[clock.source] || clock.source);
      if (clock.set_ago !== null && clock.set_ago !== undefined) setBy += ', ' + agoText(clock.set_ago);
      detail.textContent = setBy + ' · NTP ' + (NTP_STATES[clock.ntp_state] || clock.ntp_state);
    }
  }

  function fillClockForm(clock) {
    var syncSelect = document.getElementById('clockSync');
    syncSelect.innerHTML = '';
    var matched = false;
    for (var i = 0; i < SYNC_CHOICES.length; i++) {
      var opt = el('option', { value: SYNC_CHOICES[i].value, text: SYNC_CHOICES[i].label });
      if (SYNC_CHOICES[i].value === clock.sync) {
        opt.selected = true;
        matched = true;
      }
      syncSelect.appendChild(opt);
    }
    if (!matched) {
      // A combination set with AT+TIMESYNC, e.g. "ntp,host".
      var custom = el('option', { value: clock.sync, text: 'Custom: ' + clock.sync.replace(/,/g, ', ') });
      custom.selected = true;
      syncSelect.appendChild(custom);
    }

    document.getElementById('clockNtp').value = clock.ntp_server || '';

    var tzSelect = document.getElementById('clockTz');
    var tzCustom = document.getElementById('clockTzCustom');
    tzSelect.innerHTML = '';
    var zones = clock.zones || [];
    var inList = false;
    for (var z = 0; z < zones.length; z++) {
      var zopt = el('option', { value: zones[z], text: zones[z].replace(/_/g, ' ') });
      if (zones[z] === clock.timezone) {
        zopt.selected = true;
        inList = true;
      }
      tzSelect.appendChild(zopt);
    }
    var customOpt = el('option', { value: CUSTOM_TZ, text: 'Custom POSIX rule…' });
    tzSelect.appendChild(customOpt);
    if (!inList) {
      customOpt.selected = true;
      tzCustom.value = clock.timezone || '';
    }
    tzCustom.hidden = inList;
  }

  function refreshClock() {
    clockRequest('GET', '/clock')
      .then(showClockStatus)
      .catch(function () { /* keep the last value shown */ });
  }

  function loadClockSettings() {
    setClockMessage('Loading…');
    clockRequest('GET', '/settings/time')
      .then(function (clock) {
        fillClockForm(clock);
        showClockStatus(clock);
        setClockMessage('');
      })
      .catch(function (error) {
        setClockMessage('Could not read the time settings: ' + error.message, true);
      });
  }

  function saveClockSettings() {
    var tzSelect = document.getElementById('clockTz');
    var tz = tzSelect.value === CUSTOM_TZ ? document.getElementById('clockTzCustom').value.trim() : tzSelect.value;
    var params = {
      sync: document.getElementById('clockSync').value,
      ntp: document.getElementById('clockNtp').value.trim(),
      tz: tz
    };
    setClockMessage('Saving…');
    clockRequest('PUT', '/settings/time', params)
      .then(function (reply) {
        fillClockForm(reply.clock);
        showClockStatus(reply.clock);
        if (reply.result === 'saved') {
          setClockMessage('Saved.');
          offerBrowserTime();   // in case the browser source was just turned on
        } else {
          setClockMessage('Applied, but could not be saved to the SD card.', true);
        }
      })
      .catch(function (error) {
        setClockMessage('Not saved: ' + error.message, true);
      });
  }

  function syncClockNow() {
    setClockMessage('Asking the NTP server…');
    clockRequest('PUT', '/clock/sync')
      .then(function (reply) {
        if (reply.result === 'ntp-requested') {
          setClockMessage('Request sent. The time updates within a few seconds if the server answers.');
          setTimeout(refreshClock, 3000);
        } else {
          setClockMessage('NTP is not available: check that it is selected above and WiFi is up.', true);
        }
      })
      .catch(function (error) {
        setClockMessage('Sync failed: ' + error.message, true);
      });
  }

  // --- Firmware ----------------------------------------------------------
  //
  // Lists the .uf2 files on the SD card (top level, FIRMWARE/, DOWNLOADS/),
  // uploads new ones into FIRMWARE/, and installs one: the Pico checks the
  // file, stages it, restarts into its bootloader to install it, and this
  // page reloads once the board answers with a new boot ID.

  var fwInfo = null;
  var fwBusy = false;

  function setFwMessage(text, isError) {
    var msg = document.getElementById('fwMessage');
    if (!msg) return;
    msg.textContent = text || '';
    msg.className = 'settings-message' + (isError ? ' error' : '');
  }

  function sizeText(bytes) {
    if (bytes >= 1048576) return (bytes / 1048576).toFixed(2) + ' MB';
    return Math.max(1, Math.round(bytes / 1024)) + ' KB';
  }

  function errorText(xhrOrText, fallback) {
    var text = typeof xhrOrText === 'string' ? xhrOrText : (xhrOrText.responseText || '');
    var lines = text.split('\n');
    return lines[1] || lines[0] || fallback;
  }

  function buildFirmwareSection() {
    var fileInput = el('input', { type: 'file', id: 'fwFile', accept: '.uf2' });
    return el('section', { className: 'settings-section', id: 'settingsFirmware', hidden: 'hidden' }, [
      el('h3', { text: 'Firmware' }),
      el('div', { className: 'settings-field' }, [
        el('span', { className: 'settings-label', text: 'Running' }),
        el('div', { className: 'fw-running', id: 'fwRunning', text: '…' }),
        el('div', { className: 'settings-detail', id: 'fwPolicy' })
      ]),
      el('div', { className: 'fw-warning', id: 'fwNoOta', hidden: 'hidden',
        text: 'This firmware was installed without the bootloader, so it cannot update itself. ' +
              'Install a -factory.uf2 file once with the Pico\'s BOOTSEL button; after that, updates work from here.' }),
      el('div', { className: 'settings-field' }, [
        el('span', { className: 'settings-label', text: 'Firmware files on the SD card' }),
        el('div', { id: 'fwFiles', text: '…' }),
        el('span', { className: 'settings-hint', text: 'Use the -factory.uf2 file from a build. The board checks a file before installing it, and keeps its current firmware if the file is not right.' })
      ]),
      el('div', { id: 'fwConfirm' }),
      el('div', { className: 'settings-field' }, [
        el('span', { className: 'settings-label', text: 'Upload a .uf2 from this computer (saved to FIRMWARE/)' }),
        el('div', { className: 'fw-upload' }, [
          fileInput,
          el('button', { type: 'button', className: 'settings-primary', id: 'fwUpload', text: 'Upload' })
        ]),
        el('div', { className: 'fw-progress', id: 'fwProgress', hidden: 'hidden' }, [el('div', { id: 'fwProgressBar' })])
      ]),
      el('div', { className: 'settings-message', id: 'fwMessage', role: 'status', 'aria-live': 'polite' })
    ]);
  }

  function showSection(id) {
    var items = document.querySelectorAll('.settings-menu-item');
    for (var i = 0; i < items.length; i++) {
      var on = items[i].getAttribute('data-section') === id;
      items[i].className = 'settings-menu-item' + (on ? ' active' : '');
      var section = document.getElementById(items[i].getAttribute('data-section'));
      if (section) section.hidden = !on;
    }
    if (id === 'settingsFirmware') loadFirmware();
  }

  function renderFirmware(info) {
    fwInfo = info;
    document.getElementById('fwRunning').textContent = info.version + ' build ' + info.build + ' (' + info.chip + ')';
    var policy = info.signatures_required
      ? 'Only files signed with a trusted key are accepted (' + info.trusted_keys + ' key' + (info.trusted_keys === 1 ? '' : 's') + ' loaded).'
      : 'Unsigned files are accepted (require_signatures is off).';
    if (info.write_grant_required && !info.write_grant_active) {
      policy += ' Press the write-enable button before uploading or installing.';
    }
    document.getElementById('fwPolicy').textContent = policy;
    document.getElementById('fwNoOta').hidden = !!info.ota;

    var holder = document.getElementById('fwFiles');
    holder.innerHTML = '';
    if (!info.files.length) {
      holder.appendChild(el('div', { className: 'fw-empty', text: 'No .uf2 files found in the top level, FIRMWARE/ or DOWNLOADS/. Upload one below.' }));
    } else {
      var table = el('table', { className: 'fw-list' });
      for (var i = 0; i < info.files.length; i++) {
        (function (f) {
          var install = el('button', { type: 'button', className: 'fw-install', text: 'Install' });
          install.disabled = !info.ota;
          install.addEventListener('click', function () { confirmInstall(f.path); });
          var actions = el('td', { className: 'fw-actions' }, [install]);
          if (f.deletable) {
            var del = el('button', { type: 'button', className: 'fw-delete', text: 'Delete' });
            del.addEventListener('click', function () { deleteFirmware(f.path); });
            actions.appendChild(del);
          }
          var buildLine = el('span', { className: 'fw-build', text: f.build ? 'build ' + f.build : 'build not found' });
          if (f.running) buildLine.appendChild(el('span', { className: 'fw-tag', text: 'running now' }));
          table.appendChild(el('tr', null, [
            el('td', { className: 'fw-name' }, [
              document.createTextNode(f.path),
              buildLine,
              el('span', { className: 'fw-meta', text: sizeText(f.size) + (f.modified_display ? ' · ' + f.modified_display : '') })
            ]),
            actions
          ]));
        })(info.files[i]);
      }
      holder.appendChild(table);
      if (info.truncated) holder.appendChild(el('div', { className: 'fw-empty', text: 'More files exist than can be listed; tidy up FIRMWARE/ to see them all.' }));
    }
  }

  function loadFirmware() {
    if (fwBusy) return;
    clockRequest('GET', '/settings/firmware')
      .then(renderFirmware)
      .catch(function (error) {
        document.getElementById('fwFiles').textContent = '';
        setFwMessage('Could not read the firmware list: ' + error.message, true);
      });
  }

  function clearConfirm() {
    var box = document.getElementById('fwConfirm');
    if (box) box.innerHTML = '';
  }

  function confirmInstall(path) {
    if (fwBusy) return;
    setFwMessage('');
    var chosen = fwInfo && fwInfo.files.filter(function (f) { return f.path === path; })[0];
    var note = chosen && chosen.running ? ' This is the build already running, so it would reinstall the same firmware.' : '';
    var box = document.getElementById('fwConfirm');
    box.innerHTML = '';
    var go = el('button', { type: 'button', className: 'settings-primary', text: 'Install and restart' });
    var cancel = el('button', { type: 'button', text: 'Cancel' });
    go.addEventListener('click', function () { installFirmware(path); });
    cancel.addEventListener('click', clearConfirm);
    box.appendChild(el('div', { className: 'fw-confirm' }, [
      el('p', { text: 'Install ' + path + '? The board checks the file, then restarts to install it. ' +
                      'Keep the power on until this page comes back (usually under a minute). ' +
                      'Any core loading or file transfer in progress will be interrupted.' + note }),
      el('div', { className: 'settings-actions' }, [go, cancel])
    ]));
    go.focus();
  }

  function sdStateBoot() {
    return fetch('/sd-state', { cache: 'no-store' })
      .then(function (r) { return r.ok ? r.text() : ''; })
      .then(function (t) { var m = /(?:^|\s)boot=(\S+)/.exec(t); return m ? m[1] : null; })
      .catch(function () { return null; });
  }

  function setFwControls(disabled) {
    var buttons = document.querySelectorAll('#settingsFirmware button, #fwFile');
    for (var i = 0; i < buttons.length; i++) buttons[i].disabled = disabled;
  }

  function installFirmware(path) {
    fwBusy = true;
    setFwControls(true);
    pauseClockRefresh(true);
    setFwMessage('Checking ' + path + ' and writing it to flash… keep the power on.');
    sdStateBoot().then(function (oldBoot) {
      return fetch('/firmware/install?' + queryString({ path: path }), { method: 'PUT', cache: 'no-store' })
        .then(function (r) {
          return r.text().then(function (t) {
            if (!r.ok) throw new Error(errorText(t, 'HTTP ' + r.status));
            clearConfirm();
            setFwMessage('Installing and restarting… keep the power on. This page reloads by itself.');
            waitForRestart(oldBoot, Date.now());
          });
        });
    }).catch(function (error) {
      fwBusy = false;
      setFwControls(false);
      pauseClockRefresh(false);
      if (fwInfo) renderFirmware(fwInfo);
      clearConfirm();
      setFwMessage('Not installed: ' + error.message + '. The current firmware is unchanged.', true);
    });
  }

  function waitForRestart(oldBoot, started) {
    setTimeout(function check() {
      sdStateBoot().then(function (boot) {
        if (boot && boot !== oldBoot) {
          setFwMessage('Done: the board restarted. Reloading…');
          location.reload();
          return;
        }
        if (Date.now() - started > 180000) {
          setFwMessage('The board has not come back after 3 minutes. Check its power and WiFi, then reload this page.', true);
          return;
        }
        setTimeout(check, 2000);
      });
    }, 4000);
  }

  function uploadName(name) {
    var clean = name.replace(/[^A-Za-z0-9._\-+() ]/g, '_').replace(/\.\.+/g, '.').replace(/^[. ]+/, '');
    if (!/\.uf2$/i.test(clean)) clean += '.uf2';
    if (clean.length > 64) clean = clean.slice(0, 60).replace(/[ .]+$/, '') + '.uf2';
    return clean;
  }

  function pauseClockRefresh(paused) {
    if (paused && clockTimer) {
      clearInterval(clockTimer);
      clockTimer = null;
    } else if (!paused && !clockTimer && !document.getElementById('settingsOverlay').hidden) {
      clockTimer = setInterval(refreshClock, 5000);
    }
  }

  function uploadFirmware() {
    if (fwBusy) return;
    var input = document.getElementById('fwFile');
    var file = input.files && input.files[0];
    if (!file) {
      setFwMessage('Choose a .uf2 file first.', true);
      return;
    }
    if (!/\.uf2$/i.test(file.name)) {
      setFwMessage('That is not a .uf2 file.', true);
      return;
    }
    var name = uploadName(file.name);
    var target = (fwInfo ? fwInfo.upload_dir : 'FIRMWARE') + '/' + name;
    var replacing = fwInfo && fwInfo.files.some(function (f) { return f.path.toLowerCase() === target.toLowerCase(); });

    fwBusy = true;
    setFwControls(true);
    pauseClockRefresh(true);
    clearConfirm();
    var progress = document.getElementById('fwProgress');
    var bar = document.getElementById('fwProgressBar');
    bar.style.width = '0';
    setFwMessage('Checking the board is ready…');

    function done(ok, message) {
      fwBusy = false;
      setFwControls(false);
      pauseClockRefresh(false);
      progress.hidden = true;
      setFwMessage(message, !ok);
      if (ok) input.value = '';
      loadFirmware();
    }

    // Ask first: if the board refuses while the browser is still sending the
    // file, the browser only sees the connection close, not the reason.
    fetch('/firmware/upload?' + queryString({ name: name, check: '1' }), { method: 'PUT', cache: 'no-store' })
      .then(function (r) {
        return r.text().then(function (t) {
          if (!r.ok) throw new Error(errorText(t, 'HTTP ' + r.status));
        });
      })
      .then(function () { sendFile(); })
      .catch(function (error) { done(false, 'Upload not started: ' + error.message); });

    function sendFile() {
    progress.hidden = false;
    setFwMessage((replacing ? 'Replacing ' : 'Uploading ') + target + '…');
    var xhr = new XMLHttpRequest();
    xhr.open('PUT', '/firmware/upload?' + queryString({ name: name }), true);
    xhr.setRequestHeader('Content-Type', 'application/octet-stream');
    xhr.upload.onprogress = function (e) {
      if (e.lengthComputable) bar.style.width = Math.round(100 * e.loaded / e.total) + '%';
    };
    xhr.onload = function () {
      if (xhr.status >= 200 && xhr.status < 300) done(true, 'Uploaded ' + target + '. Choose Install next to it to update.');
      else done(false, 'Upload failed: ' + errorText(xhr, 'HTTP ' + xhr.status));
    };
    xhr.onerror = function () {
      done(false, 'Upload failed: the connection to the board was lost part-way. Check WiFi and try again.');
    };
    xhr.send(file);
    }
  }

  function deleteFirmware(path) {
    if (fwBusy) return;
    clearConfirm();
    setFwMessage('Deleting ' + path + '…');
    clockRequest('PUT', '/firmware/delete', { path: path })
      .then(function (info) {
        renderFirmware(info);
        setFwMessage('Deleted ' + path + '.');
      })
      .catch(function (error) {
        setFwMessage('Not deleted: ' + error.message, true);
      });
  }

  var savedBusy = false;

  function openSettings() {
    var overlay = ensureSettingsDialog();
    overlay.hidden = false;
    // The page reloads itself when the SD card changes (an upload, a delete,
    // a fetched core); hold that off while the dialog is open. It catches up
    // when the dialog closes.
    savedBusy = !!window.m65Busy;
    window.m65Busy = true;
    loadClockSettings();
    var fw = document.getElementById('settingsFirmware');
    if (fw && !fw.hidden) loadFirmware();
    var upload = document.getElementById('fwUpload');
    if (upload && !upload.m65Bound) {
      upload.m65Bound = true;
      upload.addEventListener('click', uploadFirmware);
    }
    if (clockTimer) clearInterval(clockTimer);
    clockTimer = setInterval(refreshClock, 5000);
    var close = document.getElementById('settingsClose');
    if (close) close.focus();
  }

  function closeSettings() {
    if (fwBusy) {
      setFwMessage('Please wait: an upload or install is in progress.', true);
      return;
    }
    window.m65Busy = savedBusy;
    clearConfirm();
    var overlay = document.getElementById('settingsOverlay');
    if (overlay) overlay.hidden = true;
    if (clockTimer) {
      clearInterval(clockTimer);
      clockTimer = null;
    }
    var button = document.getElementById('settingsButton');
    if (button) button.focus();
  }

  function init() {
    injectStyles();
    addCogButton();
    offerBrowserTime();
  }

  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', init);
  } else {
    init();
  }
})();

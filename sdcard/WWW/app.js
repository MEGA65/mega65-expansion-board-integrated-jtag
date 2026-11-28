(function () {
  'use strict';

  var filterText = '';
  var selectedIndex = -1;

  function ensureFilterBadge() {
    var badge = document.getElementById('filterBadge');
    if (!badge && document.body) {
      badge = document.createElement('div');
      badge.id = 'filterBadge';
      badge.className = 'filter-badge';
      badge.hidden = true;
      document.body.appendChild(badge);
    }
    return badge;
  }

  function ensureLaunchOverlay() {
    var overlay = document.getElementById('launchOverlay');
    if (!overlay && document.body) {
      overlay = document.createElement('div');
      overlay.id = 'launchOverlay';
      overlay.className = 'launch-overlay';
      overlay.setAttribute('aria-live', 'polite');
      overlay.innerHTML =
        '<div class="launch-panel">' +
          '<div class="launch-title">Warp Core</div>' +
          '<div class="launch-subtitle">Beaming core down via JTAG...</div>' +
          '<div class="launch-progress"><span id="launchProgress"></span></div>' +
        '</div>';
      document.body.appendChild(overlay);
    }
    return overlay;
  }

  function showLaunchOverlay() {
    var overlay = ensureLaunchOverlay();
    var bar = document.getElementById('launchProgress');
    if (!overlay || !bar) return;
    overlay.style.position = 'fixed';
    overlay.style.inset = '0';
    overlay.style.zIndex = '1000';
    overlay.style.display = 'flex';
    overlay.style.alignItems = 'center';
    overlay.style.justifyContent = 'center';
    overlay.style.background = 'radial-gradient(circle at 50% 44%, rgba(124, 8, 8, 0.38), rgba(2, 4, 8, 0.92) 58%), rgba(2, 4, 8, 0.88)';
    overlay.classList.add('active');
    bar.style.transition = 'none';
    bar.style.width = '0%';
    bar.offsetHeight;
    bar.style.transition = 'width 10s linear';
    bar.style.width = '100%';
  }

  function afterPaint(callback) {
    if (window.requestAnimationFrame) {
      requestAnimationFrame(function () {
        setTimeout(callback, 60);
      });
    } else {
      setTimeout(callback, 60);
    }
  }

  function launchCore(url) {
    showLaunchOverlay();
    afterPaint(function () {
      fetch(url, { method: 'GET', cache: 'no-store', headers: { 'Accept': 'text/plain' } })
        .then(function (response) {
          return response.text().then(function (text) {
            if (!response.ok) throw new Error(text || response.status);
            location.reload();
          });
        })
        .catch(function () {
          var overlay = document.getElementById('launchOverlay');
          if (overlay) overlay.classList.add('failed');
          setTimeout(function () {
            location.reload();
          }, 1200);
        });
    });
  }

  function deleteCore(url, name) {
    if (!confirm('Delete ' + name + '?')) return;
    fetch(url, { method: 'PUT', cache: 'no-store' })
      .then(function (response) {
        return response.text().then(function (text) {
          if (!response.ok) throw new Error(text || response.status);
          location.reload();
        });
      })
      .catch(function (error) {
        alert('Delete failed: ' + error.message);
      });
  }

  function launchTarget(link) {
    var resolver = document.createElement('a');
    resolver.href = link.href;
    return {
      path: resolver.pathname,
      request: resolver.pathname + resolver.search
    };
  }

  function launchCoreLink(link) {
    var row = link;
    while (row && row.tagName && row.tagName.toLowerCase() !== 'tr') row = row.parentNode;
    if (row && row.getAttribute && row.getAttribute('data-kind') === 'PARTIAL') return false;
    var target = launchTarget(link);
    if (target.path !== '/jtag') return true;
    launchCore(target.request);
    return false;
  }

  function entryRows() {
    var rows = document.querySelectorAll ? document.querySelectorAll('tbody tr.entry-row') : [];
    var out = [];
    for (var i = 0; i < rows.length; i++) {
      if (rows[i].querySelector && rows[i].querySelector('a.start')) out.push(rows[i]);
    }
    return out;
  }

  function rowSearchText(row) {
    var name = row.querySelector('.core-name');
    var meta = row.querySelector('.meta');
    return (
      ((name && name.textContent) || '') + ' ' +
      ((meta && meta.textContent) || '') + ' ' +
      (row.getAttribute('data-kind') || '')
    ).toLowerCase();
  }

  function visibleRows() {
    var rows = entryRows();
    var out = [];
    for (var i = 0; i < rows.length; i++) {
      if (rows[i].style.display !== 'none') out.push(rows[i]);
    }
    return out;
  }

  function clearSelection() {
    var rows = entryRows();
    for (var i = 0; i < rows.length; i++) rows[i].classList.remove('selected');
  }

  function setSelectedIndex(index) {
    var rows = visibleRows();
    clearSelection();
    if (!rows.length) {
      selectedIndex = -1;
      return;
    }
    selectedIndex = ((index % rows.length) + rows.length) % rows.length;
    rows[selectedIndex].classList.add('selected');
    if (rows[selectedIndex].scrollIntoView) rows[selectedIndex].scrollIntoView({ block: 'nearest' });
  }

  function updateFilterBadge(count) {
    var badge = ensureFilterBadge();
    if (!badge) return;
    if (!filterText) {
      badge.hidden = true;
      badge.textContent = '';
      return;
    }
    badge.hidden = false;
    badge.textContent = 'Filter: ' + filterText + ' (' + count + ')';
  }

  function applyFilter(selectFirst) {
    var needle = filterText.toLowerCase();
    var rows = entryRows();
    var current = visibleRows()[selectedIndex] || null;
    for (var i = 0; i < rows.length; i++) {
      rows[i].style.display = (!needle || rowSearchText(rows[i]).indexOf(needle) >= 0) ? '' : 'none';
    }
    var visible = visibleRows();
    updateFilterBadge(visible.length);
    if (!visible.length) {
      clearSelection();
      selectedIndex = -1;
    } else if (selectFirst) {
      setSelectedIndex(0);
    } else {
      var keep = visible.indexOf ? visible.indexOf(current) : -1;
      setSelectedIndex(keep >= 0 ? keep : 0);
    }
  }

  function activateSelected() {
    var rows = visibleRows();
    if (!rows.length) return;
    if (selectedIndex < 0 || selectedIndex >= rows.length) setSelectedIndex(0);
    rows = visibleRows();
    if (rows[selectedIndex].getAttribute && rows[selectedIndex].getAttribute('data-kind') === 'PARTIAL') return;
    var link = rows[selectedIndex].querySelector('a.start');
    if (!link) return;
    var target = launchTarget(link);
    if (target.path === '/jtag') {
      launchCore(target.request);
    } else {
      window.location.href = link.href;
    }
  }

  function keyTargetIsTextInput(target) {
    if (!target || !target.tagName) return false;
    var tag = target.tagName.toLowerCase();
    return tag === 'input' || tag === 'textarea' || tag === 'select' || target.isContentEditable;
  }

  function keyHandler(event) {
    if (keyTargetIsTextInput(event.target) || event.ctrlKey || event.metaKey || event.altKey) return;
    if (event.key === 'ArrowDown') {
      setSelectedIndex(selectedIndex < 0 ? 0 : selectedIndex + 1);
      event.preventDefault();
    } else if (event.key === 'ArrowUp') {
      setSelectedIndex(selectedIndex < 0 ? visibleRows().length - 1 : selectedIndex - 1);
      event.preventDefault();
    } else if (event.key === 'Enter') {
      activateSelected();
      event.preventDefault();
    } else if (event.key === 'Escape') {
      filterText = '';
      applyFilter(false);
      event.preventDefault();
    } else if (event.key === 'Backspace') {
      if (filterText) {
        filterText = filterText.slice(0, -1);
        applyFilter(true);
        event.preventDefault();
      }
    } else if (event.key && event.key.length === 1) {
      filterText += event.key;
      applyFilter(true);
      event.preventDefault();
    }
  }

  function armKeyboardFocus() {
    if (!document.body || !document.body.focus) return;
    if (!document.body.hasAttribute('tabindex')) document.body.setAttribute('tabindex', '-1');
    try {
      document.body.focus({ preventScroll: true });
    } catch (e) {
      document.body.focus();
    }
  }

  // --- Date/time --------------------------------------------------------
  //
  // On every page load the browser offers its local time to the Pico. The
  // firmware decides whether to use it (see the Date/Time settings: NTP wins
  // while it is in sync, and the browser source can be turned off).

  var SYNC_CHOICES = [
    { value: 'all', label: 'All sources (NTP, browser, host)' },
    { value: 'ntp', label: 'NTP only' },
    { value: 'browser', label: 'Browser only' },
    { value: 'host', label: 'Host only (e.g. MEGA65 Commander)' },
    { value: 'none', label: 'Disabled' }
  ];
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
      .catch(function () { /* older firmware or not allowed: ignore */ });
  }

  function agoText(seconds) {
    if (seconds === null || seconds === undefined) return 'never';
    if (seconds < 60) return seconds + ' s ago';
    if (seconds < 3600) return Math.floor(seconds / 60) + ' min ago';
    if (seconds < 172800) return Math.floor(seconds / 3600) + ' h ago';
    return Math.floor(seconds / 86400) + ' days ago';
  }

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

  function ensureSettingsDialog() {
    var overlay = document.getElementById('settingsOverlay');
    if (overlay) return overlay;

    var menuTime = el('button', { type: 'button', className: 'settings-menu-item active', 'data-section': 'time', text: 'DATE/TIME' });
    var menu = el('nav', { className: 'settings-menu', 'aria-label': 'Settings sections' }, [menuTime]);

    var nowValue = el('div', { className: 'settings-now', id: 'clockNow', text: '…' });
    var nowDetail = el('div', { className: 'settings-detail', id: 'clockDetail' });

    var syncSelect = el('select', { id: 'clockSync' });
    var ntpInput = el('input', { id: 'clockNtp', type: 'text', maxlength: '63', spellcheck: 'false', autocomplete: 'off', placeholder: 'pool.ntp.org' });
    var tzSelect = el('select', { id: 'clockTz' });
    var tzCustom = el('input', { id: 'clockTzCustom', type: 'text', maxlength: '63', spellcheck: 'false', autocomplete: 'off', placeholder: 'e.g. AEST-10AEDT,M10.1.0,M4.1.0/3', hidden: 'hidden' });

    var section = el('section', { className: 'settings-section', id: 'settingsTime' }, [
      el('h3', { text: 'Date/Time' }),
      el('div', { className: 'settings-field' }, [el('span', { className: 'settings-label', text: 'Pico time' }), nowValue, nowDetail]),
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
      el('div', { className: 'settings-body' }, [menu, section])
    ]);
    overlay = el('div', { className: 'settings-overlay', id: 'settingsOverlay', hidden: 'hidden' }, [dialog]);
    document.body.appendChild(overlay);

    overlay.addEventListener('click', function (event) {
      if (event.target === overlay) closeSettings();
    });
    closeButton.addEventListener('click', closeSettings);
    overlay.addEventListener('keydown', function (event) {
      if (event.key === 'Escape') {
        closeSettings();
        event.preventDefault();
      }
      event.stopPropagation();   // keep the core-list shortcuts out of the dialog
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
    if (now) now.textContent = clock.time;
    if (detail) {
      var parts = ['Set by ' + (SOURCE_NAMES[clock.source] || clock.source)];
      if (clock.set_ago !== null && clock.set_ago !== undefined) parts[0] += ', ' + agoText(clock.set_ago);
      parts.push('NTP ' + (NTP_STATES[clock.ntp_state] || clock.ntp_state));
      detail.textContent = parts.join(' · ');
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
        setClockMessage('Could not read the time settings: ' + error.message +
          '. The board may need newer firmware.', true);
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

  function openSettings() {
    var overlay = ensureSettingsDialog();
    overlay.hidden = false;
    loadClockSettings();
    if (clockTimer) clearInterval(clockTimer);
    clockTimer = setInterval(refreshClock, 5000);
    var close = document.getElementById('settingsClose');
    if (close) close.focus();
  }

  function closeSettings() {
    var overlay = document.getElementById('settingsOverlay');
    if (overlay) overlay.hidden = true;
    if (clockTimer) {
      clearInterval(clockTimer);
      clockTimer = null;
    }
    var button = document.getElementById('settingsButton');
    if (button) button.focus();
  }

  function initSettings() {
    var button = document.getElementById('settingsButton');
    if (button) button.addEventListener('click', openSettings);
    offerBrowserTime();
  }

  window.launchCoreLink = launchCoreLink;
  window.deleteCore = deleteCore;
  document.addEventListener('keydown', keyHandler);
  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', armKeyboardFocus);
    document.addEventListener('DOMContentLoaded', initSettings);
  } else {
    armKeyboardFocus();
    initSettings();
  }
})();

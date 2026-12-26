#include "../include/web_assets.h"
#include "../include/html_out.h"
/*
 * ESP32 MMDVM Hotspot
 * Copyright (c) 2025-2026 PD2EMC and PD8JO
 *
 * Amateur Radio Non-Commercial License: free for licensed radio amateurs,
 * no commercial use without the written consent of the authors.
 * See LICENSE in the project root:
 * https://github.com/javastraat/esp32_mmdvm_hotspot
 */

/*
 * WiFi Configuration Page (adapted from hotspot wifi_config.h)
 * WiFi network settings and management for 6 slots
 */

#ifndef WEB_SYSTEM_WIFI_H
#define WEB_SYSTEM_WIFI_H

#include <Arduino.h>
#include <WiFi.h>
#include "src/web/include/styles.h"
#include "src/web/include/navigation.h"
#include "src/web/include/utils.h"

extern String wifiSlotLabel[6];
extern String wifiSlotSsid[6];
extern String wifiSlotPass[6];

extern String wifiApSsid;
extern String wifiApPassword;
extern uint8_t wifiApChannel;
extern uint8_t wifiMaxRetries;
extern bool softAPActive;

inline String getSystemWifiPageHTML()
{
  HtmlOut html;
  html.reserve(49000);
  html = "<!DOCTYPE html><html lang='en'><head>";
  html += "<meta charset='UTF-8'>"
          "<meta name='viewport' content='width=device-width, initial-scale=1.0'>"
          "<title>WiFi Configuration</title>";
  html += getSharedStyles();
  html += "</head><body>";
  html += getNavigation("system-wifi");

  html += "<div class='container'>"
          "<h1>WiFi Configuration</h1>"
          "<p>Configure WiFi network connection and access point settings.</p>"
          "<div class='admin-grid'>";

  // Card 1: Current WiFi Status
  html += "<div class='card'>"
          "<h3>Current WiFi Status</h3>";
  if (WiFi.isConnected())
  {
    html += "<div class='status connected'>Status: Connected</div>";
    html += "<div class='metric'><span class='metric-label'>SSID:</span><span class='metric-value'>" + WiFi.SSID() + "</span></div>";
    html += "<div class='metric'><span class='metric-label'>IP Address:</span><span class='metric-value'>" + WiFi.localIP().toString() + "</span></div>";
    html += "<div class='metric'><span class='metric-label'>Gateway:</span><span class='metric-value'>" + WiFi.gatewayIP().toString() + "</span></div>";
    html += "<div class='metric'><span class='metric-label'>Subnet Mask:</span><span class='metric-value'>" + WiFi.subnetMask().toString() + "</span></div>";
    html += "<div class='metric'><span class='metric-label'>DNS Server:</span><span class='metric-value'>" + WiFi.dnsIP().toString() + "</span></div>";
    int rssi = WiFi.RSSI();
    String signalQuality = (rssi >= -50) ? "Excellent" : (rssi >= -60) ? "Good"
                                                     : (rssi >= -70)   ? "Fair"
                                                                       : "Weak";
    html += "<div class='metric'><span class='metric-label'>Signal Strength:</span><span class='metric-value'>" + String(rssi) + " dBm (" + signalQuality + ")</span></div>";
    html += "<div class='metric'><span class='metric-label'>Channel:</span><span class='metric-value'>" + String(WiFi.channel()) + "</span></div>";
    html += "<div class='metric'><span class='metric-label'>MAC Address:</span><span class='metric-value'>" + WiFi.macAddress() + "</span></div>";
  }
  else if (softAPActive)
  {
    html += "<div class='status warning'>Status: Access Point Mode</div>";
    html += "<div class='metric'><span class='metric-label'>SSID:</span><span class='metric-value'>" + WiFi.softAPSSID() + "</span></div>";
    html += "<div class='metric'><span class='metric-label'>AP IP:</span><span class='metric-value'>" + WiFi.softAPIP().toString() + "</span></div>";
    html += "<div class='metric'><span class='metric-label'>Clients:</span><span class='metric-value'>" + String(WiFi.softAPgetStationNum()) + "</span></div>";
    html += "<div class='metric'><span class='metric-label'>Channel:</span><span class='metric-value'>" + String(WiFi.channel()) + "</span></div>";
    html += "<div class='metric'><span class='metric-label'>MAC Address:</span><span class='metric-value'>" + WiFi.softAPmacAddress() + "</span></div>";
  }
  else
  {
    html += "<div class='status disconnected'>Status: Disconnected</div>";
    html += "<div class='metric'><span class='metric-label'>MAC Address:</span><span class='metric-value'>" + WiFi.macAddress() + "</span></div>";
  }
  html += "</div>";

  // Combined Card: Slot Selector + Network Configuration
  html += "<div class='card'>"
          "<h3>Configure WiFi Networks</h3>"
          "<div class='info'>Configure up to 6 WiFi networks. The ESP32 will try these in order if the previous fails.</div>"
          "<form onsubmit=\"return false;\">"
          "<input type='hidden' id='currentSlot' value='0'>"
          "<div class='metric' style='position:relative;'>"
          "<span class='metric-label'>Select Slot:</span>"
          "<select id='slotSelector' style='width: 120px; padding-right: 8px; margin-left: 8px;'>";
  for (int i = 0; i < 6; i++)
  {
    String escapedLabel = wifiSlotLabel[i];
    escapedLabel.replace("&", "&amp;");
    escapedLabel.replace("<", "&lt;");
    escapedLabel.replace(">", "&gt;");
    escapedLabel.replace("\"", "&quot;");
    String optText = "Slot " + String(i + 1) + ": " + escapedLabel;
    if (wifiSlotSsid[i].length() > 0)
    {
      String escapedSsid = wifiSlotSsid[i];
      escapedSsid.replace("&", "&amp;");
      escapedSsid.replace("<", "&lt;");
      escapedSsid.replace(">", "&gt;");
      escapedSsid.replace("\"", "&quot;");
      optText += " (" + escapedSsid + ")";
    }
    html += "<option value='" + String(i) + "'>" + optText + "</option>";
  }
  html += "</select>"
          "</div>"
          "<div style='margin-top:16px;'></div>"
          "<div class='metric' style='position:relative;'>"
          "<span class='metric-label'>Label:</span>";
  html += "<input type='text' id='labelInput' placeholder='Network label' maxlength='20' value='" + htmlEscape(wifiSlotLabel[0]) + "' style='box-sizing:border-box; width:120px; padding-right:8px; margin-left:8px;'>";
  html += "</div>"
          "<div class='metric' style='position:relative;'>"
          "<span class='metric-label'>WiFi SSID:</span>";
  html += "<input type='text' id='ssidInput' placeholder='WiFi network name' value='" + htmlEscape(wifiSlotSsid[0]) + "' style='box-sizing:border-box; width:120px; padding-right:8px; margin-left:8px;' autocomplete='username'>";
  html += "</div>"
          "<div class='metric' style='position:relative;'>"
          "<span class='metric-label'>WiFi Password:</span>";
  html += "<input type='password' id='passwordInput' placeholder='WiFi password' value='" + htmlEscape(wifiSlotPass[0]) + "' style='box-sizing:border-box; width:120px; padding-right:28px; margin-left:8px;' autocomplete='current-password'>";
  html += "<span id='password-eye' style=\"position:absolute; right:8px; top:50%; transform:translateY(-50%); cursor:pointer;\" onclick=\"togglePasswordVisibility('passwordInput', this)\"><svg width=18 height=18 viewBox='0 0 24 24' fill='none' stroke='currentColor' stroke-width='2' stroke-linecap='round' stroke-linejoin='round'><path d='M1 12s4-7 11-7 11 7 11 7-4 7-11 7-11-7-11-7z'/><circle cx='12' cy='12' r='3'/></svg></span>"
          "</div>"
          "<div class='action-buttons-vertical' style='margin-top:10px;'>"
          "<button type='button' onclick='saveWifiSlot()' class='btn btn-success' style='width:100%;margin-bottom:8px;'>Save This Network</button>"
          "<button type='button' id='connectNowBtn' onclick='connectNow()' class='btn btn-primary' style='width:100%;margin-bottom:8px;'>Connect now</button>";
  if (softAPActive)
    html += "<button type='button' onclick='saveAndLeaveSetup()' class='btn btn-warning' style='width:100%;margin-bottom:8px;'>Save and leave setup</button>";
  html += "<button type='button' onclick='resetSlot()' class='btn btn-danger' style='width:100%;'>Reset Slot</button>"
          "</div>"
          "<div id='connect-result' class='info' style='display:none;margin-top:10px;'></div>"
          "</form>"
          "</div>";

  // Card 3: Available Networks
  html += "<div class='card'>"
          "<h3>Available Networks</h3>"
          "<button class='btn btn-warning' onclick='scanNetworks()'>Scan for Networks</button>"
          "<div id='scan-results' class='scan-results' style='display:none;'>"
          "<div id='networks'>Scanning...</div>"
          "</div>"
          "</div>";

  // Card 4: WiFi Access Point
  html += "<div class='card'>"
          "<h3>WiFi Access Point</h3>"
          "<form onsubmit=\"return false;\">"
          "<div class='metric' style='position:relative;'>"
          "<span class='metric-label'>AP SSID:</span>";
  html += "<input type='text' id='wifi-ap-ssid' value='" + htmlEscape(wifiApSsid) + "' maxlength='32' style='width: 120px; padding-right: 8px;' autocomplete='username'>";
  html += "</div>"
          "<div class='metric' style='position:relative;'>"
          "<span class='metric-label'>AP Password:</span>";
  html += "<input type='password' id='wifi-ap-password' value='" + htmlEscape(wifiApPassword) + "' minlength='8' maxlength='63' style='width: 104px; padding-right: 24px;' autocomplete='current-password'>";
  html += "<span id='wifi-ap-password-eye' style=\"position:absolute; right:8px; top:50%; transform:translateY(-50%); cursor:pointer;\" onclick=\"togglePasswordVisibility('wifi-ap-password', this)\"><svg width=18 height=18 viewBox='0 0 24 24' fill='none' stroke='currentColor' stroke-width='2' stroke-linecap='round' stroke-linejoin='round'><path d='M1 12s4-7 11-7 11 7 11 7-4 7-11 7-11-7-11-7z'/><circle cx='12' cy='12' r='3'/></svg></span>"
          "</div>"
          "<div class='metric' style='position:relative;'>"
          "<span class='metric-label'>AP Channel:</span>";
  html += "<input type='text' id='wifi-ap-channel' value='" + String(wifiApChannel) + "' style='width: 120px; padding-right: 8px;'>";
  html += "</div>"
          "<div class='metric' style='position:relative;'>"
          "<span class='metric-label'>Max Retries:</span>";
  html += "<input type='text' id='wifi-max-retries' value='" + String(wifiMaxRetries) + "' style='width: 120px; padding-right: 8px;'>";
  html += "</div>"
          "<p style='font-size:0.85em;color:#666;margin-top:10px;'>WiFi AP is used as fallback when connection fails. Password must be at least 8 characters.</p>"
          "<div class='action-buttons-vertical' style='margin-top:15px;'>"
          "<button class='btn btn-success' type='button' onclick='saveWifiApSettings()'>Save &amp; Reboot</button>"
          "<button class='btn btn-danger' type='button' onclick='resetWifiApSettings()'>Reset to Default</button>"
          "</div>"
          "</form>"
          "</div>";

  html += "</div>"; // close admin-grid

  // Save All & Reboot button
  html += "<div class='action-buttons-vertical' style='margin-top:20px;'>"
          "<button class='btn btn-success' onclick='saveAllWifiSettings()'>Save All &amp; Reboot</button>"
          "</div>"
          "<div class='info' style='margin-top:20px'>"
          "<strong>Note:</strong> WiFi slot changes are saved immediately without a reboot. Use <b>Save All &amp; Reboot</b> to save the current slot and AP settings together, then reboot."
          "</div>";

  html += "<script src='/js/system-wifi-1.js?v=" WEB_ASSETS_HASH "'></script>";   // web/js/system-wifi-1.js
  html += "<script>";
  html += R"JS(
  function connectMsg(html, cls) {
    var el = document.getElementById('connect-result');
    el.className = cls || 'info'; el.innerHTML = html; el.style.display = 'block';
  }
  function esc(t) { var d = document.createElement('div'); d.textContent = t; return d.innerHTML; }
  window.connectNow = function() {
    var slot = document.getElementById('currentSlot').value;
    var label = document.getElementById('labelInput').value;
    var ssid = document.getElementById('ssidInput').value;
    var password = document.getElementById('passwordInput').value;
    if (!ssid) { showAlert('Fill in the network name (SSID) first'); return; }
    if (password.length > 0 && password.length < 8) { showAlert('The password must be at least 8 characters'); return; }
    var btn = document.getElementById('connectNowBtn');
    btn.disabled = true;
    connectMsg('Trying <b>' + esc(ssid) + '</b>... (up to 45 seconds)');
    fetch('/api/wifi-connect-now', {method: 'POST', headers: {'Content-Type': 'application/x-www-form-urlencoded'},
      body: 'slot=' + slot + '&label=' + encodeURIComponent(label) + '&ssid=' + encodeURIComponent(ssid) + '&password=' + encodeURIComponent(password)})
    .then(function(r) { return r.text().then(function(t) { if (!r.ok) throw new Error(t); }); })
    .then(function() {
      var tries = 0, started = Date.now();
      (function poll() {
        fetch('/api/wifi-connect-status', {cache: 'no-store'}).then(function(r) { return r.json(); }).then(function(d) {
          if (d.state === 'ok') {
            btn.disabled = false;
            connectMsg('Connected to <b>' + esc(d.ssid) + '</b>, IP ' + esc(d.ip) + '. Saved in slot ' + (d.slot + 1) + '.' +
              (d.ap ? ' The setup Wi-Fi stays on for a few minutes, then closes by itself.' : ''), 'status connected');
            loadSlot(d.slot);
            return;
          }
          if (d.state === 'failed') {
            btn.disabled = false;
            connectMsg('Could not connect to <b>' + esc(ssid) + '</b>. Nothing was saved, the old settings stay.', 'status disconnected');
            return;
          }
          if (Date.now() - started < 55000) setTimeout(poll, 1000);
          else { btn.disabled = false; connectMsg('No result yet. Reload the page to see the current status.'); }
        }).catch(function() {
          if (Date.now() - started < 55000) { setTimeout(poll, 1500); return; }
          btn.disabled = false;
          connectMsg('Lost contact with the hotspot. If it connected, it is now on <b>' + esc(ssid) + '</b>. Join that network and open the IP shown on the LCD. If the attempt failed, it goes back to its saved networks.');
        });
      })();
    })
    .catch(function(err) { btn.disabled = false; connectMsg('Error: ' + esc(err.message || String(err)), 'status disconnected'); });
  };
  window.saveAndLeaveSetup = function() {
    var slot = document.getElementById('currentSlot').value;
    var label = document.getElementById('labelInput').value;
    var ssid = document.getElementById('ssidInput').value;
    var password = document.getElementById('passwordInput').value;
    if (!ssid) { showAlert('Fill in the network name (SSID) first'); return; }
    if (password.length > 0 && password.length < 8) { showAlert('The password must be at least 8 characters'); return; }
    showConfirm('Save ' + esc(ssid) + ' in slot ' + (parseInt(slot) + 1) + ' and close the setup Wi-Fi?', function() {
      var post = function(url, body) { return fetch(url, {method: 'POST', headers: {'Content-Type': 'application/x-www-form-urlencoded'}, body: body}); };
      post('/api/save-wifi-slot', 'slot=' + slot + '&label=' + encodeURIComponent(label) + '&ssid=' + encodeURIComponent(ssid) + '&password=' + encodeURIComponent(password))
      .then(function(r) { if (!r.ok) throw new Error('saving the slot failed'); return post('/api/wifi-leave-setup', ''); })
      .then(function(r) { if (!r.ok) throw new Error("setup AP could not be closed"); return r.text(); })
      .then(function(msg) {
        connectMsg(esc(msg) + '<br><br>Switch your phone\'s hotspot (<b>' + esc(ssid) + '</b>) back on now: the hotspot finds it within a minute or two. ' +
          'Then open the IP shown on the LCD from a device on that network. If it does not connect, the setup Wi-Fi comes back by itself.', 'status connected');
      })
      .catch(function(err) { connectMsg('Error: ' + esc(err.message || String(err)), 'status disconnected'); });
    });
  };
)JS";
  html += "</script>";
  html += "</div>"; // Close container
  html += getFooter();
  html += "</body></html>";
  return html;
}

#endif // WEB_SYSTEM_WIFI_H

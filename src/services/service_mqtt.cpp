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
 * service_mqtt.cpp - MQTT Client Implementation
 */

#include "src/services/service_mqtt.h"
#include "src/system/system_logger.h"
#include "src/system/system_eth.h"
#include "src/system/system_power.h"
#include "src/system/ce_logic.h"
#include <atomic>
#include <esp_attr.h>
#include "include/config.h"
#include <WiFi.h>
#include <WiFiClient.h>

extern String mqttMqttClientTaskTopic;
extern String mqttHardwareTopic;
extern bool mqttHardwareInfoLog;
extern uint16_t mqttSendHardwareInfo;

// Runtime settings (loaded from NVS in main .ino)
extern String mqttBroker;
extern uint16_t mqttPort;
extern String mqttUser;
extern String mqttPassword;
extern String mqttStatusTopic;
extern String mqttSubscribeTopic;
extern String mqttCommandToken;
extern String mdnsHostname;

// MQTT status variables
static std::atomic<bool> mqttConnected{false};
static unsigned long lastMqttAttempt = 0;
static unsigned long subscribedAt = 0;
static bool rebootRequested = false;
static bool mqttRecovering = false;

static constexpr uint32_t MQTT_ACTIVE = 0x4d515454;
RTC_NOINIT_ATTR static volatile uint32_t mqttOperation;

struct MqttSettings {
  String broker, user, password, statusTopic, hardwareTopic, subscribeTopic, clientId;
  uint16_t port, hardwareInterval;
  bool hardwareLog;
};
static MqttSettings running;

// Task handle for stack monitoring
TaskHandle_t mqttTaskHandle = NULL;

// PubSubClient 2.8 spins on available() while waiting for CONNACK. Give the idle task
// a chance to run even when the peer accepts TCP but sends no MQTT response.
class MqttWifiClient : public WiFiClient {
public:
  int available() override {
    const int bytes = WiFiClient::available();
    if (bytes <= 0) vTaskDelay(1);
    return bytes;
  }
};

static MqttWifiClient wifiClient;
static PubSubClient mqttClient(wifiClient);

// Forward declarations
static void mqttTask(void *parameter);
static void mqttCallback(char *topic, byte *payload, unsigned int length);
static void publishHardwareInfo();

/*
 * Initialize MQTT task
 */
// PubSubClient keeps one buffer and one socket: the MQTT task (loop, reconnect, hardware info) and
// every task that calls publishMqtt() (DMR, lookup, Wi-Fi, web) take turns through this lock.
// Recursive: a message received in loop() may publish from its callback.
static SemaphoreHandle_t mqttLock()
{
  static SemaphoreHandle_t m = xSemaphoreCreateRecursiveMutex();
  return m;
}
static unsigned mqttGuardDepth = 0;
struct MqttGuard {
  SemaphoreHandle_t mutex;
  bool ok;
  explicit MqttGuard(uint32_t ms) : mutex(mqttLock()),
      ok(mutex && xSemaphoreTakeRecursive(mutex, pdMS_TO_TICKS(ms)) == pdTRUE) {
    if (ok && mqttGuardDepth++ == 0) mqttOperation = MQTT_ACTIVE;
  }
  ~MqttGuard() {
    if (ok) {
      if (--mqttGuardDepth == 0) mqttOperation = 0;
      xSemaphoreGiveRecursive(mutex);
    }
  }
};

bool mqttRecoveryActive() { return mqttRecovering; }

bool mqttSetCommandToken(const String &token) {
  MqttGuard guard(250);
  if (!guard.ok) return false;
  mqttCommandToken = token;
  return true;
}

void initMqttTask()
{
  const auto reset = esp_reset_reason();
  mqttRecovering = mqttOperation == MQTT_ACTIVE &&
    (reset == ESP_RST_PANIC || reset == ESP_RST_INT_WDT || reset == ESP_RST_TASK_WDT || reset == ESP_RST_WDT);
  mqttOperation = 0;
  if (mqttRecovering) {
    addLogMessage("[MQTT Task] Paused after an unexpected reset during MQTT activity. Check the broker settings and reboot to retry.");
    return;
  }
  if (!mqttLock() || !mqttClient.setBufferSize(1024)) {
    addLogMessage("[MQTT Task] Insufficient memory to start MQTT");
    return;
  }

  char macSuffix[9];
  snprintf(macSuffix, sizeof(macSuffix), "%08X", (uint32_t)(ESP.getEfuseMac() & 0xFFFFFFFF));
  // The web settings are applied on reboot. PubSubClient keeps a pointer to the hostname.
  running = {mqttBroker, mqttUser, mqttPassword, mqttStatusTopic, mqttHardwareTopic,
             mqttSubscribeTopic, mdnsHostname + "-" + macSuffix,
             mqttPort, mqttSendHardwareInfo, mqttHardwareInfoLog};
  mqttClient.setServer(running.broker.c_str(), running.port);
  mqttClient.setCallback(mqttCallback);
  mqttClient.setSocketTimeout(3);
  wifiClient.setConnectionTimeout(3000);

  // Create MQTT task on core 0
  BaseType_t result = xTaskCreatePinnedToCore(
      mqttTask,           // Task function
      "MQTT Task",        // Task name
      MQTT_TASK_STACK,    // Stack size
      NULL,               // Parameters
      MQTT_TASK_PRIORITY, // Priority
      &mqttTaskHandle,    // Task handle
      0                   // Core 0
  );
  if (result != pdPASS) addLogMessage("[MQTT Task] Insufficient stack memory to start MQTT");
}

/*
 * MQTT callback for incoming messages (subscriptions)
 */
static void mqttCallback(char *topic, byte *payload, unsigned int length)
{
  // String message = "";
  // for (unsigned int i = 0; i < length; i++)
  // {
  //   message += (char)payload[i];
  // }
  String message;
  message.reserve(length);         // ← pre-allocate
  for (unsigned int i = 0; i < length; i++) {
      message += (char)payload[i];
  }

  // Skip announce/info messages published by this device itself
  // (the announce contains "cmd" inside usage/example fields, so don't rely on its absence)
  if (message.indexOf("\"info\":") >= 0)
  {
    return;
  }

  addLogMessage("[MQTT Task] Command received on " + String(topic));

  // Extract a JSON string field value: finds "key":"value" and returns value
  auto extractJsonString = [](const String &json, const char *key) -> String {
    String search = String("\"") + key + "\"";
    int keyPos = json.indexOf(search);
    if (keyPos < 0) return "";
    int colon = json.indexOf(':', keyPos + search.length());
    if (colon < 0) return "";
    int quote1 = json.indexOf('"', colon + 1);
    if (quote1 < 0) return "";
    int quote2 = json.indexOf('"', quote1 + 1);
    if (quote2 < 0) return "";
    return json.substring(quote1 + 1, quote2);
  };

  // Token is always required — reject if none is configured or if it doesn't match
  if (mqttCommandToken.length() == 0)
  {
    addLogMessage("[MQTT Task] Command rejected: no token configured (set one in MQTT settings)");
    return;
  }
  String token = extractJsonString(message, "token");
  if (token != mqttCommandToken)
  {
    addLogMessage("[MQTT Task] Command rejected: invalid or missing token");
    return;
  }

  // Dispatch command
  String cmd = extractJsonString(message, "cmd");

  if (cmd == "reboot")
  {
    // Ignore immediate replay on subscription and return from loop() before restarting.
    if (millis() - subscribedAt < 3000) {
      addLogMessage("[MQTT Task] Reboot ignored immediately after subscribing");
      return;
    }
    rebootRequested = true;
  }
  else if (cmd == "get_hardware")
  {
    addLogMessage("[MQTT Task] Command: get_hardware");
    publishHardwareInfo();
  }
  else if (cmd == "get_status")
  {
    addLogMessage("[MQTT Task] Command: get_status");
    unsigned long uptime = millis() / 1000;
    String status = "{\"status\":\"online\",\"uptime_seconds\":" + String(uptime) + "}";
    mqttClient.publish(running.statusTopic.c_str(), status.c_str());
  }
  else
  {
    addLogMessage("[MQTT Task] Command unknown: " + cmd);
  }
}

/*
 * Reconnect to MQTT broker
 */
static void reconnectMqtt()
{
  // Only attempt reconnection at configured interval
  if (millis() - lastMqttAttempt < MQTT_RECONNECT_INTERVAL)
  {
    return;
  }

  lastMqttAttempt = millis();

  // Check if any network is available
  if (WiFi.status() != WL_CONNECTED && !ethConnected)
  {
    return;
  }

  addLogMessage("[MQTT Task] Attempting connection to " + running.broker + ":" + String(running.port));

  const bool connected = running.user.length()
    ? mqttClient.connect(running.clientId.c_str(), running.user.c_str(), running.password.c_str())
    : mqttClient.connect(running.clientId.c_str());

  if (connected)
  {
    mqttConnected = true;
    addLogMessage("[MQTT Task] Connected to broker as " + running.clientId);

    // Subscribe to topic if configured
    if (running.subscribeTopic.length() > 0)
    {
      subscribedAt = millis();
      mqttClient.subscribe(running.subscribeTopic.c_str());
      addLogMessage("[MQTT Task] Subscribed to: " + running.subscribeTopic);

#if MQTT_CMD_ANNOUNCE
      // Announce available commands — token is always required
      String announce = "{\"info\":\"Commands available\","
                        "\"commands\":[\"reboot\",\"get_hardware\",\"get_status\"],"
                        "\"token_required\":true,"
                        "\"usage\":{\"cmd\":\"<command>\",\"token\":\"<your_token>\"},"
                        "\"example\":{\"cmd\":\"reboot\",\"token\":\"<your_token>\"},"
                        "\"client\":\"" + running.clientId + "\"}";
      mqttClient.publish(running.subscribeTopic.c_str(), announce.c_str());
      addLogMessage("[MQTT Task] Command announce published to: " + running.subscribeTopic);
#endif
    }

    // Publish connection message
    String connectMsg = "{\"status\":\"connected\",\"client\":\"" + running.clientId + "\"}";
    mqttClient.publish(running.statusTopic.c_str(), connectMsg.c_str());

    // Publish hardware information
    publishHardwareInfo();
  }
  else
  {
    mqttConnected = false;
    addLogMessage("[MQTT Task] Connection failed, rc=" + String(mqttClient.state()));
  }
}

/*
 * MQTT task - maintains connection and handles communication
 */
static void mqttTask(void *parameter)
{
  addLogMessage("[MQTT Task] Started");
  unsigned long lastHardwareInfoSent = 0;
  while (true)
  {
    {
      MqttGuard guard(500);
      if (guard.ok) {
        if (!mqttClient.connected()) {
          mqttConnected = false;
          reconnectMqtt();
          lastHardwareInfoSent = millis();
        } else {
          mqttConnected = mqttClient.loop();
          const unsigned long now = millis();
          if (mqttConnected && now - lastHardwareInfoSent >= (unsigned long)running.hardwareInterval * 1000UL) {
            publishHardwareInfo();
            lastHardwareInfoSent = now;
          }
        }
        if (rebootRequested) {
          addLogMessage("[MQTT Task] Command: reboot");
          mqttClient.publish(running.statusTopic.c_str(), "{\"status\":\"rebooting\"}");
        }
      }
    }
    if (rebootRequested) {
      vTaskDelay(pdMS_TO_TICKS(500));
      ESP.restart();
    }
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

/*
 * Publish message to MQTT topic
 */
bool publishMqtt(const char *topic, const char *payload)
{
  if (!mqttConnected)
    return false;
  bool result;
  {
    MqttGuard g(100);              // a radio task never waits long: the message is dropped instead
    if (!g.ok || !mqttClient.connected())
      return false;
    result = mqttClient.publish(topic, payload);
  }

  if (running.hardwareLog)
  {
    if (result)
    {
      addLogMessage("[MQTT Task] Published to " + String(topic) + ": " + String(payload));
    }
    else
    {
      addLogMessage("[MQTT Task] Failed to publish to " + String(topic));
    }
  }

  return result;
}

/*
 * Publish message to MQTT topic (String overload)
 */
bool publishMqtt(const char *topic, String payload)
{
  return publishMqtt(topic, payload.c_str());
}

/*
 * Check if MQTT is connected
 */
bool isMqttConnected()
{
  return mqttConnected.load();
}

/*
 * Publish hardware information to MQTT (called on connect)
 */
static void publishHardwareInfo()
{
  MqttGuard g(1000);
  if (!g.ok) return;
  if (!mqttConnected || !mqttClient.connected())
  {
    return;
  }

  // Build JSON with hardware information
  String json = "{";

  // System Hardware
  json += "\"chip_model\":\"" + String(ESP.getChipModel()) + "\",";
  json += "\"chip_revision\":" + String(ESP.getChipRevision()) + ",";

  // Chip ID from EFuse MAC
  uint64_t chipId = ESP.getEfuseMac();
  char chipIdStr[18];
  snprintf(chipIdStr, sizeof(chipIdStr), "%04X%08X", (uint16_t)(chipId >> 32), (uint32_t)chipId);
  json += "\"chip_id\":\"" + String(chipIdStr) + "\",";

  json += "\"cpu_cores\":" + String(ESP.getChipCores()) + ",";
  json += "\"cpu_freq_mhz\":" + String(ESP.getCpuFreqMHz()) + ",";

  // CPU Temperature
  float tempC = cpuTemperatureC();
  if (tempC > -40 && tempC < 125)
  {
    json += "\"cpu_temp_c\":" + String(tempC, 1) + ",";
  }

  // Memory
  json += "\"heap_size_kb\":" + String(ESP.getHeapSize() / 1024.0, 1) + ",";
  json += "\"free_heap_kb\":" + String(ESP.getFreeHeap() / 1024.0, 1) + ",";
  json += "\"min_free_heap_kb\":" + String(ESP.getMinFreeHeap() / 1024.0, 1) + ",";
  json += "\"max_alloc_heap_kb\":" + String(ESP.getMaxAllocHeap() / 1024.0, 1) + ",";

  // PSRAM (if available)
  if (ESP.getPsramSize() > 0)
  {
    json += "\"psram_size_mb\":" + String(ESP.getPsramSize() / 1024 / 1024) + ",";
    json += "\"free_psram_kb\":" + String(ESP.getFreePsram() / 1024.0, 1) + ",";
  }

  // Flash Storage
  json += "\"flash_size_mb\":" + String(ESP.getFlashChipSize() / 1024 / 1024) + ",";
  json += "\"flash_speed_mhz\":" + String(ESP.getFlashChipSpeed() / 1000000) + ",";

  // Flash Mode
  const char *flashModes[] = {"QIO", "QOUT", "DIO", "DOUT", "Fast Read", "Slow Read"};
  FlashMode_t flashMode = ESP.getFlashChipMode();
  String flashModeStr = (flashMode < 6) ? flashModes[flashMode] : "Unknown";
  json += "\"flash_mode\":\"" + flashModeStr + "\",";

  json += "\"sketch_size_kb\":" + String(ESP.getSketchSize() / 1024.0, 1) + ",";
  json += "\"free_sketch_space_kb\":" + String(ESP.getFreeSketchSpace() / 1024.0, 1) + ",";

  // Software
  unsigned long uptimeSeconds = millis() / 1000;
  json += "\"uptime_seconds\":" + String(uptimeSeconds) + ",";

  // Reset reason
  esp_reset_reason_t resetReason = esp_reset_reason();
  const char *resetReasons[] = {"Unknown", "Power-on", "External", "Software", "Panic", "Interrupt WDT", "Task WDT", "Other WDT", "Deepsleep", "Brownout", "SDIO"};
  String resetReasonStr = (resetReason < 11) ? resetReasons[resetReason] : "Unknown";
  json += "\"reset_reason\":\"" + resetReasonStr + "\",";

  json += "\"sdk_version\":\"" + String(ESP.getSdkVersion()) + "\",";

#ifdef ESP_ARDUINO_VERSION_STR
  json += "\"arduino_core\":\"" + String(ESP_ARDUINO_VERSION_STR) + "\",";
#endif

  json += "\"build_date\":\"" + String(__DATE__) + " " + String(__TIME__) + "\",";

  // Network info
  json += "\"wifi_ssid\":\"" + jsonEscape(WiFi.SSID()) + "\",";
  json += "\"wifi_rssi\":" + String(WiFi.RSSI()) + ",";
  json += "\"ip_address\":\"" + WiFi.localIP().toString() + "\",";
  json += "\"mac_address\":\"" + WiFi.macAddress() + "\"";

  json += "}";

  // Publish to hardware topic
  if (mqttClient.publish(running.hardwareTopic.c_str(), json.c_str()))
  {
    if (running.hardwareLog)
      addLogMessage(String("[MQTT Task] Hardware info published to ") + running.hardwareTopic);
  }
  else
  {
    addLogMessage("[MQTT Task] Failed to publish hardware info");
  }
}

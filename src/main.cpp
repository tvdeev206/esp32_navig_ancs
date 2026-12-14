#include <Arduino.h>
#include <esp_system.h>
#include <soc/soc.h>
#include <soc/rtc_cntl_reg.h>
#include "esp32notifications.h"
#include "nav_parser.h"
#include "oled_ui.h"

// ============================================================================
// HARDWARE & APP CONFIGURATION
// ============================================================================
static const char*   BLE_DEVICE_NAME   = "ESP32-Nav-HUD";
static const uint8_t OLED_SDA_PIN      = 21;
static const uint8_t OLED_SCL_PIN      = 22;
static const uint8_t OLED_I2C_ADDR     = 0x3C;

// Optional active piezo buzzer or vibration motor (set to -1 to disable)
static const int8_t  BUZZER_PIN        = 25;

// Set to true while testing if you want ANY iOS notification to appear on OLED
static const bool    ALLOW_ALL_APPS    = false;

// ============================================================================
// RUNTIME STATE
// ============================================================================
static BLENotifications notifications;
static OledNavUI oled;

static portMUX_TYPE stateMux = portMUX_INITIALIZER_UNLOCKED;
static NavInstruction pendingNav;
static bool hasPendingNav = false;

static NavInstruction activeNav;
static volatile bool bleConnected = false;
static volatile bool bleStateDirty = false;

// Demo mode (trigger by typing "DEMO" in Serial Monitor)
static bool demoMode = false;
static uint8_t demoIndex = 0;
static uint32_t lastDemoStepMs = 0;

struct DemoSample {
  const char* appId;
  const char* title;
  const char* message;
};

static const DemoSample kDemoSamples[] = {
    {"com.apple.Maps",  "500 m", "Đi thẳng trên Đường Lê Lợi"},
    {"com.apple.Maps",  "200 m", "Rẽ phải vào Đường Nguyễn Huệ"},
    {"com.google.Maps", "150 m", "Giữ bên trái vào Võ Văn Kiệt"},
    {"com.google.Maps", "80 m",  "Đi vào vòng xoay, lối ra thứ 2 vào Hai Bà Trưng"},
    {"com.apple.Maps",  "50 m",  "Rẽ trái vào Pasteur"},
    {"com.waze.iphone", "30 m",  "Quay đầu tại Ngã Tư Hàng Xanh"},
    {"com.apple.Maps",  "0 m",   "Bạn đã đến điểm đến"}
};

void triggerBuzzerAlert() {
  if (BUZZER_PIN < 0) return;
  digitalWrite(BUZZER_PIN, HIGH);
  delay(60);
  digitalWrite(BUZZER_PIN, LOW);
}

void pushInstructionSafe(const NavInstruction& nav) {
  portENTER_CRITICAL(&stateMux);
  pendingNav = nav;
  hasPendingNav = true;
  portEXIT_CRITICAL(&stateMux);
}

// Called from BLE task when iPhone connects or disconnects
void onBLEStateChanged(BLENotifications::State state) {
  if (state == BLENotifications::StateConnected) {
    Serial.println("[BLE] Connected to iPhone!");
    bleConnected = true;
    bleStateDirty = true;
  } else {
    Serial.println("[BLE] Disconnected. Re-advertising...");
    bleConnected = false;
    bleStateDirty = true;
    notifications.startAdvertising();
  }
}

// Called from BLE task when a new iOS ANCS notification arrives
void onNotificationArrived(const ArduinoNotification* notification,
                           const Notification* rawNotificationData) {
  (void)rawNotificationData;
  if (!notification) return;

  String appId   = notification->type;
  String title   = notification->title;
  String message = notification->message;

  Serial.println("--------------------------------------------");
  Serial.printf("[ANCS] App:     %s\n", appId.c_str());
  Serial.printf("[ANCS] Title:   %s\n", title.c_str());
  Serial.printf("[ANCS] Message: %s\n", message.c_str());

  if (!ALLOW_ALL_APPS && !isNavigationApp(appId)) {
    Serial.println("[ANCS] Ignored (not a navigation app).");
    return;
  }

  NavInstruction parsed = parseNavNotification(appId, title, message);
  Serial.printf("[NAV]  %s | %s | %s\n",
                parsed.distanceText.c_str(),
                parsed.actionLabel.c_str(),
                parsed.streetText.c_str());

  pushInstructionSafe(parsed);
}

// Allows testing OLED arrows & parser from Serial Monitor without an iPhone
void handleSerialCommands() {
  if (!Serial.available()) return;

  String line = Serial.readStringUntil('\n');
  line.trim();
  if (line.length() == 0) return;

  if (line.equalsIgnoreCase("DEMO")) {
    demoMode = !demoMode;
    demoIndex = 0;
    lastDemoStepMs = 0;
    Serial.printf("[SIM] Demo mode %s\n", demoMode ? "STARTED" : "STOPPED");
    return;
  }

  if (line.startsWith("TEST ") || line.startsWith("test ")) {
    demoMode = false;
    String body = line.substring(5);
    NavInstruction nav = parseNavNotification("com.apple.Maps", "", body);
    pushInstructionSafe(nav);
    Serial.printf("[SIM] Rendered: %s | %s | %s\n",
                  nav.distanceText.c_str(),
                  nav.actionLabel.c_str(),
                  nav.streetText.c_str());
    return;
  }

  Serial.println("Commands: DEMO | TEST In 200 m, turn right onto Main Street");
}

void setup() {
  // Prevent false brownout reboots during the initial BLE radio current spike on USB power
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);

  Serial.begin(115200);
  delay(600);
  Serial.printf("\n[BOOT] Reset reason code: %d\n", static_cast<int>(esp_reset_reason()));

  if (BUZZER_PIN >= 0) {
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);
  }

  if (oled.begin(OLED_SDA_PIN, OLED_SCL_PIN, OLED_I2C_ADDR)) {
    Serial.println("[OLED] SSD1306 initialized.");
    oled.showWaitingForPair(BLE_DEVICE_NAME);
  } else {
    Serial.println("[OLED] WARNING: SSD1306 not found at 0x3C (SDA=21, SCL=22).");
  }

  notifications.setConnectionStateChangedCallback(onBLEStateChanged);
  notifications.setNotificationCallback(onNotificationArrived);
  notifications.begin(BLE_DEVICE_NAME);

  Serial.println("============================================");
  Serial.printf("ESP32 ANCS Navigator ready as \"%s\"\n", BLE_DEVICE_NAME);
  Serial.println("Pair with iPhone via Bluetooth (or nRF Connect)");
  Serial.println("and enable 'Share System Notifications'.");
  Serial.println("Serial test commands: DEMO | TEST <text>");
  Serial.println("============================================");
}

void loop() {
  handleSerialCommands();

  // Optional demo reel cycling all maneuvers every 3 seconds
  if (demoMode && (millis() - lastDemoStepMs >= 3000)) {
    lastDemoStepMs = millis();
    const DemoSample& s = kDemoSamples[demoIndex];
    demoIndex = (demoIndex + 1) % (sizeof(kDemoSamples) / sizeof(kDemoSamples[0]));
    pushInstructionSafe(parseNavNotification(s.appId, s.title, s.message));
  }

  // Handle BLE connection state UI updates on main task
  if (bleStateDirty) {
    bleStateDirty = false;
    if (bleConnected) {
      if (activeNav.valid) {
        oled.showInstruction(activeNav, true);
      } else {
        oled.showConnectedReady();
      }
    } else if (!demoMode) {
      oled.showWaitingForPair(BLE_DEVICE_NAME);
    }
  }

  // Safely consume new navigation instruction from BLE callback
  bool gotNew = false;
  portENTER_CRITICAL(&stateMux);
  if (hasPendingNav) {
    activeNav = pendingNav;
    hasPendingNav = false;
    gotNew = true;
  }
  portEXIT_CRITICAL(&stateMux);

  if (gotNew) {
    oled.showInstruction(activeNav, bleConnected);
    triggerBuzzerAlert();
  } else if (activeNav.valid) {
    oled.tick(activeNav, bleConnected);
  }

  delay(20);
}

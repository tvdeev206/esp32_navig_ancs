#include "nav_parser.h"
#include <ctype.h>

bool isNavigationApp(const String& appBundleId) {
  String id = appBundleId;
  id.toLowerCase();
  return id.indexOf("com.apple.maps") >= 0 ||
         id.indexOf("com.google.maps") >= 0 ||
         id.indexOf("com.waze") >= 0 ||
         id.indexOf("com.komoot") >= 0 ||
         id.indexOf("com.sygic") >= 0;
}

String friendlyAppName(const String& appBundleId) {
  String id = appBundleId;
  id.toLowerCase();
  if (id.indexOf("apple.maps") >= 0)  return "Apple Maps";
  if (id.indexOf("google.maps") >= 0) return "Google Maps";
  if (id.indexOf("waze") >= 0)        return "Waze";
  if (id.indexOf("komoot") >= 0)      return "Komoot";
  if (id.indexOf("sygic") >= 0)       return "Sygic";
  return "Nav";
}

// Decodes one UTF-8 codepoint at index `i` and advances `i`.
static uint32_t nextUtf8Codepoint(const String& s, int& i) {
  uint8_t c0 = static_cast<uint8_t>(s[i]);
  if (c0 < 0x80) {
    i += 1;
    return c0;
  }
  if ((c0 & 0xE0) == 0xC0 && i + 1 < static_cast<int>(s.length())) {
    uint32_t cp = ((c0 & 0x1F) << 6) | (static_cast<uint8_t>(s[i + 1]) & 0x3F);
    i += 2;
    return cp;
  }
  if ((c0 & 0xF0) == 0xE0 && i + 2 < static_cast<int>(s.length())) {
    uint32_t cp = ((c0 & 0x0F) << 12) |
                  ((static_cast<uint8_t>(s[i + 1]) & 0x3F) << 6) |
                  (static_cast<uint8_t>(s[i + 2]) & 0x3F);
    i += 3;
    return cp;
  }
  if ((c0 & 0xF8) == 0xF0 && i + 3 < static_cast<int>(s.length())) {
    uint32_t cp = ((c0 & 0x07) << 18) |
                  ((static_cast<uint8_t>(s[i + 1]) & 0x3F) << 12) |
                  ((static_cast<uint8_t>(s[i + 2]) & 0x3F) << 6) |
                  (static_cast<uint8_t>(s[i + 3]) & 0x3F);
    i += 4;
    return cp;
  }
  i += 1;
  return c0;
}

// Maps Vietnamese UTF-8 codepoints to lowercase ASCII for reliable keyword matching
// (Original accented UTF-8 text is preserved untouched for U8g2 OLED rendering.)
static char foldVietnameseChar(uint32_t cp) {
  if (cp < 0x80) return static_cast<char>(tolower(static_cast<unsigned char>(cp)));
  switch (cp) {
    // a / A
    case 0x00C0: case 0x00C1: case 0x00C2: case 0x00C3: case 0x0102:
    case 0x00E0: case 0x00E1: case 0x00E2: case 0x00E3: case 0x0103:
    case 0x1EA0: case 0x1EA1: case 0x1EA2: case 0x1EA3: case 0x1EA4: case 0x1EA5:
    case 0x1EA6: case 0x1EA7: case 0x1EA8: case 0x1EA9: case 0x1EAA: case 0x1EAB:
    case 0x1EAC: case 0x1EAD: case 0x1EAE: case 0x1EAF: case 0x1EB0: case 0x1EB1:
    case 0x1EB2: case 0x1EB3: case 0x1EB4: case 0x1EB5: case 0x1EB6: case 0x1EB7:
      return 'a';
    // d / D
    case 0x0110: case 0x0111:
      return 'd';
    // e / E
    case 0x00C8: case 0x00C9: case 0x00CA: case 0x00E8: case 0x00E9: case 0x00EA:
    case 0x1EB8: case 0x1EB9: case 0x1EBA: case 0x1EBB: case 0x1EBC: case 0x1EBD:
    case 0x1EBE: case 0x1EBF: case 0x1EC0: case 0x1EC1: case 0x1EC2: case 0x1EC3:
    case 0x1EC4: case 0x1EC5: case 0x1EC6: case 0x1EC7:
      return 'e';
    // i / I
    case 0x00CC: case 0x00CD: case 0x0128: case 0x00EC: case 0x00ED: case 0x0129:
    case 0x1EC8: case 0x1EC9: case 0x1ECA: case 0x1ECB:
      return 'i';
    // o / O
    case 0x00D2: case 0x00D3: case 0x00D4: case 0x00D5: case 0x01A0:
    case 0x00F2: case 0x00F3: case 0x00F4: case 0x00F5: case 0x01A1:
    case 0x1ECC: case 0x1ECD: case 0x1ECE: case 0x1ECF: case 0x1ED0: case 0x1ED1:
    case 0x1ED2: case 0x1ED3: case 0x1ED4: case 0x1ED5: case 0x1ED6: case 0x1ED7:
    case 0x1ED8: case 0x1ED9: case 0x1EDA: case 0x1EDB: case 0x1EDC: case 0x1EDD:
    case 0x1EDE: case 0x1EDF: case 0x1EE0: case 0x1EE1: case 0x1EE2: case 0x1EE3:
      return 'o';
    // u / U
    case 0x00D9: case 0x00DA: case 0x0168: case 0x01AF:
    case 0x00F9: case 0x00FA: case 0x0169: case 0x01B0:
    case 0x1EE4: case 0x1EE5: case 0x1EE6: case 0x1EE7: case 0x1EE8: case 0x1EE9:
    case 0x1EEA: case 0x1EEB: case 0x1EEC: case 0x1EED: case 0x1EEE: case 0x1EEF:
    case 0x1EF0: case 0x1EF1:
      return 'u';
    // y / Y
    case 0x00DD: case 0x00FD:
    case 0x1EF2: case 0x1EF3: case 0x1EF4: case 0x1EF5:
    case 0x1EF6: case 0x1EF7: case 0x1EF8: case 0x1EF9:
      return 'y';
    default:
      return ' ';
  }
}

static String foldToAsciiLower(const String& utf8) {
  String out;
  out.reserve(utf8.length());
  int i = 0;
  while (i < static_cast<int>(utf8.length())) {
    uint32_t cp = nextUtf8Codepoint(utf8, i);
    out += foldVietnameseChar(cp);
  }
  return out;
}

static bool containsAny(const String& lowerText, const char* const* keywords, size_t count) {
  for (size_t i = 0; i < count; i++) {
    if (lowerText.indexOf(keywords[i]) >= 0) {
      return true;
    }
  }
  return false;
}

static NavManeuver detectManeuver(const String& foldedLower) {
  // Supports both English and Vietnamese Apple Maps / Google Maps / Waze prompts
  static const char* const kArrive[] = {
      "arrived", "arrive", "destination", "on your left", "on your right",
      "da den", "diem den", "den noi", "o ben trai", "o ben phai"};
  static const char* const kUTurn[] = {
      "u-turn", "u turn", "make a u", "turn around",
      "quay dau", "vong lai"};
  static const char* const kRoundabout[] = {
      "roundabout", "traffic circle", "rotary", "take the 1st exit",
      "take the 2nd exit", "take the 3rd exit", "exit the roundabout",
      "vong xoay", "vong xuyen", "bung binh", "loi ra thu"};
  static const char* const kSlightLeft[] = {
      "slight left", "keep left", "bear left", "stay left", "fork left",
      "giu ben trai", "chech sang trai", "di ve ben trai", "lan ben trai"};
  static const char* const kSlightRight[] = {
      "slight right", "keep right", "bear right", "stay right", "fork right",
      "giu ben phai", "chech sang phai", "di ve ben phai", "lan ben phai"};
  static const char* const kLeft[] = {
      "turn left", "sharp left", "left onto", "left toward", "left at", "left",
      "re trai", "queo trai", "ngoat trai", "sang trai"};
  static const char* const kRight[] = {
      "turn right", "sharp right", "right onto", "right toward", "right at", "right",
      "re phai", "queo phai", "ngoat phai", "sang phai"};
  static const char* const kStraight[] = {
      "continue", "straight", "head north", "head south", "head east",
      "head west", "merge", "proceed", "stay on",
      "di thang", "tiep tuc", "nhap lan", "di theo"};

  if (containsAny(foldedLower, kArrive, sizeof(kArrive) / sizeof(kArrive[0])))
    return NavManeuver::ARRIVE;
  if (containsAny(foldedLower, kUTurn, sizeof(kUTurn) / sizeof(kUTurn[0])))
    return NavManeuver::U_TURN;
  if (containsAny(foldedLower, kRoundabout, sizeof(kRoundabout) / sizeof(kRoundabout[0])))
    return NavManeuver::ROUNDABOUT;
  if (containsAny(foldedLower, kSlightLeft, sizeof(kSlightLeft) / sizeof(kSlightLeft[0])))
    return NavManeuver::SLIGHT_LEFT;
  if (containsAny(foldedLower, kSlightRight, sizeof(kSlightRight) / sizeof(kSlightRight[0])))
    return NavManeuver::SLIGHT_RIGHT;
  if (containsAny(foldedLower, kLeft, sizeof(kLeft) / sizeof(kLeft[0])))
    return NavManeuver::TURN_LEFT;
  if (containsAny(foldedLower, kRight, sizeof(kRight) / sizeof(kRight[0])))
    return NavManeuver::TURN_RIGHT;
  if (containsAny(foldedLower, kStraight, sizeof(kStraight) / sizeof(kStraight[0])))
    return NavManeuver::STRAIGHT;

  return NavManeuver::UNKNOWN;
}

static String maneuverToLabel(NavManeuver m) {
  switch (m) {
    case NavManeuver::STRAIGHT:     return "STRAIGHT";
    case NavManeuver::TURN_LEFT:    return "TURN LEFT";
    case NavManeuver::TURN_RIGHT:   return "TURN RIGHT";
    case NavManeuver::SLIGHT_LEFT:  return "KEEP LEFT";
    case NavManeuver::SLIGHT_RIGHT: return "KEEP RIGHT";
    case NavManeuver::U_TURN:       return "U-TURN";
    case NavManeuver::ROUNDABOUT:   return "ROUNDABOUT";
    case NavManeuver::ARRIVE:       return "ARRIVED";
    default:                        return "NAVIGATE";
  }
}

// Extract patterns like "200 m", "1.5 km", "1,2 km", "500 ft", "0.3 mi"
static String extractDistance(const String& text) {
  const int n = text.length();
  for (int i = 0; i < n; i++) {
    if (!isdigit(static_cast<unsigned char>(text[i]))) continue;

    int numStart = i;
    while (i < n && (isdigit(static_cast<unsigned char>(text[i])) || text[i] == '.' || text[i] == ',')) {
      i++;
    }
    int numEnd = i;

    while (i < n && text[i] == ' ') i++;
    int unitStart = i;
    while (i < n && isalpha(static_cast<unsigned char>(text[i]))) i++;
    int unitEnd = i;

    if (unitEnd > unitStart) {
      String unit = text.substring(unitStart, unitEnd);
      unit.toLowerCase();

      String normUnit;
      if (unit == "m" || unit == "meter" || unit == "meters" || unit == "metre" || unit == "metres" || unit == "met") {
        normUnit = "m";
      } else if (unit == "km" || unit == "kilometer" || unit == "kilometers" || unit == "kilometre") {
        normUnit = "km";
      } else if (unit == "ft" || unit == "foot" || unit == "feet") {
        normUnit = "ft";
      } else if (unit == "mi" || unit == "mile" || unit == "miles") {
        normUnit = "mi";
      } else if (unit == "yd" || unit == "yard" || unit == "yards") {
        normUnit = "yd";
      }

      if (normUnit.length() > 0) {
        String number = text.substring(numStart, numEnd);
        number.replace(',', '.');
        return number + " " + normUnit;
      }
    }
  }
  return "";
}

// Extracts the street name while preserving original UTF-8 Vietnamese accents
static String extractStreetUtf8(const String& originalUtf8) {
  const char* utf8Markers[] = {
      " vào ", " Vào ",
      " về hướng ", " Về hướng ",
      " theo hướng ", " Theo hướng ",
      " trên ", " Trên ",
      " onto ", " Onto ",
      " toward ", " Toward ",
      " towards ", " Towards ",
      " on ", " On "};

  for (const char* marker : utf8Markers) {
    int idx = originalUtf8.indexOf(marker);
    if (idx >= 0) {
      String tail = originalUtf8.substring(idx + strlen(marker));
      tail.trim();
      if (tail.length() > 0) return tail;
    }
  }

  String fallback = originalUtf8;
  fallback.trim();
  return fallback;
}

NavInstruction parseNavNotification(const String& appBundleId,
                                    const String& title,
                                    const String& message) {
  NavInstruction out;
  out.valid = true;
  out.appName = friendlyAppName(appBundleId);
  out.updatedAtMs = millis();

  String combined = title;
  if (combined.length() > 0 && message.length() > 0) {
    combined += " ";
  }
  combined += message;
  combined.trim();

  String folded = foldToAsciiLower(combined);

  out.maneuver = detectManeuver(folded);
  out.actionLabel = maneuverToLabel(out.maneuver);
  out.distanceText = extractDistance(title);
  if (out.distanceText.length() == 0) {
    out.distanceText = extractDistance(message);
  }
  if (out.distanceText.length() == 0) {
    out.distanceText = (out.maneuver == NavManeuver::ARRIVE) ? "0 m" : "NOW";
  }

  out.streetText = extractStreetUtf8(message.length() > 0 ? message : title);
  return out;
}

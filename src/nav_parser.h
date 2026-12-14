#pragma once

#include <Arduino.h>

enum class NavManeuver : uint8_t {
  UNKNOWN = 0,
  STRAIGHT,
  TURN_LEFT,
  TURN_RIGHT,
  SLIGHT_LEFT,
  SLIGHT_RIGHT,
  U_TURN,
  ROUNDABOUT,
  ARRIVE
};

struct NavInstruction {
  bool valid = false;
  NavManeuver maneuver = NavManeuver::UNKNOWN;
  String appName;      // "Apple Maps", "Google Maps", "Waze", etc.
  String distanceText; // e.g. "200 m", "1.2 km", "500 ft"
  String actionLabel;  // e.g. "TURN RIGHT", "ROUNDABOUT"
  String streetText;   // Cleaned instruction / street name
  uint32_t updatedAtMs = 0;
};

// Returns true if the iOS bundle ID belongs to a supported navigation app
bool isNavigationApp(const String& appBundleId);

// Human-friendly app name from iOS bundle ID
String friendlyAppName(const String& appBundleId);

// Parse ANCS title + message into a structured turn-by-turn instruction
NavInstruction parseNavNotification(const String& appBundleId,
                                    const String& title,
                                    const String& message);

#pragma once

#include <U8g2lib.h>
#include "nav_parser.h"

// Draws crisp, bold vector navigation icons inside a 34x34 box at (x, y) using U8g2
inline void drawManeuverIcon(U8G2& u, int16_t x, int16_t y, NavManeuver m) {
  u.setDrawColor(1);

  switch (m) {
    case NavManeuver::STRAIGHT:
      u.drawBox(x + 14, y + 12, 6, 20);
      u.drawTriangle(x + 17, y + 2, x + 7, y + 13, x + 27, y + 13);
      break;

    case NavManeuver::TURN_LEFT:
      u.drawBox(x + 20, y + 12, 6, 20);
      u.drawBox(x + 11, y + 12, 15, 6);
      u.drawTriangle(x + 2, y + 15, x + 12, y + 6, x + 12, y + 24);
      break;

    case NavManeuver::TURN_RIGHT:
      u.drawBox(x + 8, y + 12, 6, 20);
      u.drawBox(x + 8, y + 12, 15, 6);
      u.drawTriangle(x + 32, y + 15, x + 22, y + 6, x + 22, y + 24);
      break;

    case NavManeuver::SLIGHT_LEFT:
      u.drawBox(x + 19, y + 19, 6, 13);
      for (int i = -2; i <= 2; i++) {
        u.drawLine(x + 21 + i, y + 21, x + 10 + i, y + 10);
      }
      u.drawTriangle(x + 5, y + 5, x + 16, y + 7, x + 7, y + 16);
      break;

    case NavManeuver::SLIGHT_RIGHT:
      u.drawBox(x + 9, y + 19, 6, 13);
      for (int i = -2; i <= 2; i++) {
        u.drawLine(x + 12 + i, y + 21, x + 23 + i, y + 10);
      }
      u.drawTriangle(x + 29, y + 5, x + 18, y + 7, x + 27, y + 16);
      break;

    case NavManeuver::U_TURN:
      u.drawBox(x + 22, y + 7, 6, 25);
      u.drawBox(x + 8, y + 4, 20, 5);
      u.drawBox(x + 8, y + 7, 6, 13);
      u.drawTriangle(x + 11, y + 29, x + 3, y + 18, x + 19, y + 18);
      break;

    case NavManeuver::ROUNDABOUT:
      u.drawDisc(x + 15, y + 18, 9);
      u.setDrawColor(0);
      u.drawDisc(x + 15, y + 18, 4);
      u.setDrawColor(1);
      u.drawBox(x + 13, y + 26, 5, 6);
      u.drawTriangle(x + 31, y + 5, x + 20, y + 7, x + 28, y + 15);
      for (int i = -1; i <= 1; i++) {
        u.drawLine(x + 21 + i, y + 13, x + 27 + i, y + 8);
      }
      break;

    case NavManeuver::ARRIVE:
      u.drawDisc(x + 17, y + 12, 9);
      u.setDrawColor(0);
      u.drawDisc(x + 17, y + 12, 4);
      u.setDrawColor(1);
      u.drawTriangle(x + 9, y + 16, x + 25, y + 16, x + 17, y + 32);
      break;

    default:
      u.drawCircle(x + 17, y + 17, 13);
      u.drawTriangle(x + 17, y + 7, x + 12, y + 18, x + 22, y + 18);
      break;
  }
}

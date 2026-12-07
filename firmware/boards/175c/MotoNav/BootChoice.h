#pragma once
#include "esp_attr.h"
#include "esp_system.h"
#include "handoff.h"
#include "BootChoiceText.h"

// The bootloader build resolves this exact address from the linked application.
extern "C" {
RTC_NOINIT_ATTR volatile gps_handoff_t navigation_handoff;
}

static void startOriginalNavigation() {
  navigation_handoff.inverse = ~GPS_COOKIE;
  navigation_handoff.request = GPS_COOKIE;
  __sync_synchronize();
  esp_restart();
}

namespace boot_choice {
enum class Card { none, gps, nav };
constexpr int left = 64, width = 338, height = 90, radius = 19;
constexpr int upper = 135, lower = 243;

static Card hit(int x, int y) {
  Card card = y >= lower ? Card::nav : Card::gps;
  const int u = x - left, v = y - (card == Card::gps ? upper : lower);
  if (u < 0 || u >= width || v < 0 || v >= height) return Card::none;
  const int dx = u < radius ? radius - u : (u >= width - radius ? u - (width - radius - 1) : 0);
  const int dy = v < radius ? radius - v : (v >= height - radius ? v - (height - radius - 1) : 0);
  return dx * dx + dy * dy <= radius * radius ? card : Card::none;
}

static uint16_t blend(uint16_t bg, uint16_t fg, int alpha) {
  int r = ((bg >> 11) * (3 - alpha) + (fg >> 11) * alpha) / 3;
  int g = (((bg >> 5) & 63) * (3 - alpha) + ((fg >> 5) & 63) * alpha) / 3;
  int b = ((bg & 31) * (3 - alpha) + (fg & 31) * alpha) / 3;
  return (r << 11) | (g << 5) | b;
}

static void label(const boot_text::Label &text, int centerY, uint16_t fg, uint16_t bg) {
  const int leftX = (LCD_WIDTH - text.width) / 2, topY = centerY - text.height / 2;
  const uint16_t palette[] = {bg, blend(bg, fg, 1), blend(bg, fg, 2), fg};
  unsigned i = 0;
  for (int y = 0; y < text.height; ++y) {
    for (int x = 0; x < text.width; ++x, ++i) {
      unsigned alpha = (text.pixels[i / 4] >> (6 - 2 * (i % 4))) & 3;
      if (alpha) gfx->drawPixel(leftX + x, topY + y, palette[alpha]);
    }
  }
}

static void drawCard(Card card, Card selection, bool disabled) {
  const bool gps = card == Card::gps;
  const bool selected = selection == card;
  const int y = gps ? upper : lower;
  uint16_t bg = disabled ? 0x2124 : gps ? 0x0268 : 0x116B;
  if (selected) bg = gps ? 0x03AF : 0x0332;
  gfx->fillRoundRect(left, y, width, height, radius, selected ? 0x5FDF : bg);
  if (selected) gfx->fillRoundRect(left + 3, y + 3, width - 6, height - 6, radius - 3, bg);
  label(gps ? boot_text::gps : boot_text::nav, y + 29, disabled ? 0xBDF7 : C_WHITE, bg);
  label(gps ? boot_text::gpsInfo : boot_text::navInfo, y + 65, disabled ? 0x94B2 : 0xD6FC, bg);
}

static void render(Card selection, bool heldAtBoot, bool entering) {
  gfx->fillScreen(C_BLACK);
  label(boot_text::title, 67, C_WHITE, C_BLACK);
  const auto &status = entering ? (selection == Card::gps ? boot_text::enterGps : boot_text::enterNav)
                               : (heldAtBoot ? boot_text::release : boot_text::ready);
  label(status, 106, 0xBDF7, C_BLACK);
  drawCard(Card::gps, selection, heldAtBoot || (entering && selection != Card::gps));
  drawCard(Card::nav, selection, heldAtBoot || (entering && selection != Card::nav));
  gfx->flush();
}
} // namespace boot_choice

static void chooseNavigation() {
  using namespace boot_choice;
  if (!touchOK || !gfx->getFramebuffer()) startOriginalNavigation();
  int16_t x = 0, y = 0;
  bool contact = touch.getPoint(&x, &y, 1) != 0;
  bool heldAtBoot = contact;
  uint32_t lastContact = millis();
  Card selection = Card::none;
  render(selection, heldAtBoot, false);

  for (;;) {
    if (touch.getPoint(&x, &y, 1)) {
      lastContact = millis();
      Card underFinger = hit(x, y);
      // Only a fresh press can select. Leaving the original card cancels this gesture.
      Card next = contact ? (underFinger == selection ? selection : Card::none) : underFinger;
      contact = true;
      if (next != selection) {
        selection = next;
        render(selection, false, false);
      }
    } else if (contact && millis() - lastContact >= 90) {
      contact = false;
      if (heldAtBoot) {
        heldAtBoot = false;
        render(Card::none, false, false);
      } else if (selection != Card::none) {
        render(selection, false, true);
        delay(180); // Keep the confirmation readable before the next app clears the display.
        if (selection == Card::gps) startOriginalNavigation();
        touchIrq = false;
        return;
      }
    }
    delay(12);
  }
}

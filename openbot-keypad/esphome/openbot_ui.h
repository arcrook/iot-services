// openbot_ui.h — text helpers for the OpenBot keypad (CYD) ESPHome config.
// Pulled in via `esphome: includes:` in openbot-cyd.yaml.
// Keeps the YAML lambdas short and puts all wording in one place.
#pragma once

#include <cstdlib>
#include <ctime>
#include <string>

#include "esphome/core/time.h"

namespace ob {

// ui_state values (globals: ui_state)
enum UiState : int {
  STATUS = 0,   // idle, showing the space's current status
  ENTRY = 1,    // user is typing a number of hours
  SENDING = 2,  // request published, waiting for hardware2mqtt to answer
  SENT = 3,     // hardware2mqtt answered; showing confirmation
  FAILED = 4,   // timeout / validation / offline error
  CONFIRM_CLOSE = 5,  // CLOSE pressed once; waiting for a second press
};

// What the `handle_key` script should do after ob::handle_key() runs.
enum KeyAction : int {
  A_NONE = 0,    // ignored (e.g. busy sending)
  A_RENDER = 1,  // state changed, redraw
  A_SEND = 2,    // publish id(requested_hours)
  A_ERROR = 3,   // show id(error_text)
};

// Banner colour keys used by the `render` script.
enum Colour : int {
  C_UNKNOWN = 0,
  C_OPEN = 1,
  C_CLOSED = 2,
  C_ENTRY = 3,
  C_SENDING = 4,
  C_SENT = 5,
  C_FAILED = 6,
  C_CONFIRM = 7,
};

inline int to_int(const std::string &s, int fallback = -1) {
  if (s.empty()) return fallback;
  char *end = nullptr;
  long v = strtol(s.c_str(), &end, 10);
  return end == s.c_str() ? fallback : static_cast<int>(v);
}

// openbot/closing is a Python float epoch, e.g. "1764012345.0".
// Parsed as double: a float only has ~24 bits of mantissa (±2 min at today's epoch).
inline time_t to_epoch(const std::string &s) {
  if (s.empty()) return 0;
  return static_cast<time_t>(strtod(s.c_str(), nullptr));
}

// Same rounding as hardware2mqtt's ceil_dt(..., 15 minutes).
inline time_t round_up_15(time_t t) { return ((t + 899) / 900) * 900; }

inline std::string hhmm(time_t t) {
  if (t <= 0) return "--:--";
  return esphome::ESPTime::from_epoch_local(t).strftime("%H:%M");
}

inline std::string hours_text(int h) { return h == 1 ? "1 hour" : std::to_string(h) + " hours"; }

inline std::string duration_text(long secs) {
  if (secs < 60) return "under a minute";
  long mins = secs / 60;
  long h = mins / 60, m = mins % 60;
  if (h == 0) return std::to_string(m) + " min";
  if (m == 0) return std::to_string(h) + "h";
  return std::to_string(h) + "h " + std::to_string(m) + "m";
}

// Status is "known" once the retained openbot/state has arrived.
inline bool known(const std::string &open, const std::string &hours) { return !open.empty() || !hours.empty(); }

// hardware2mqtt publishes str(bool) -> "True" / "False".
inline bool is_open(const std::string &open, const std::string &hours) {
  if (open == "True") return true;
  if (open == "False") return false;
  return to_int(hours, 0) > 0;
}

inline int colour(int ui, const std::string &open, const std::string &hours) {
  switch (ui) {
    case ENTRY: return C_ENTRY;
    case SENDING: return C_SENDING;
    case SENT: return C_SENT;
    case FAILED: return C_FAILED;
    case CONFIRM_CLOSE: return C_CONFIRM;
    default:
      if (!known(open, hours)) return C_UNKNOWN;
      return is_open(open, hours) ? C_OPEN : C_CLOSED;
  }
}

inline std::string headline(int ui, const std::string &entry, const std::string &open, const std::string &hours) {
  switch (ui) {
    case ENTRY:
      return hours_text(to_int(entry, 0));
    case SENDING: return "Sending...";
    case SENT: return "Posted!";
    case FAILED: return "Not sent";
    case CONFIRM_CLOSE: return "Close?";
    default:
      if (!known(open, hours)) return "Waiting...";
      return is_open(open, hours) ? "OPEN" : "CLOSED";
  }
}

// now: epoch seconds, or 0 if SNTP hasn't synced yet.
inline std::string detail(int ui, const std::string &entry, const std::string &open, const std::string &hours,
                          const std::string &closing, const std::string &source, time_t now,
                          const std::string &error_text, int max_hours) {
  const std::string by = source.empty() ? "" : "\nSet via " + source;
  switch (ui) {
    case ENTRY: {
      int h = to_int(entry, 0);
      if (h > max_hours) return "Maximum is " + std::to_string(max_hours) + " hours.\nPress RESET to clear.";
      if (h == 0) return "Enter at least 1 hour.\nTo close the space press CLOSE.";
      std::string until = now > 0 ? "Open until ~" + hhmm(round_up_15(now + h * 3600L)) : "Open for " + hours_text(h);
      return until + "\nPress OPEN to post, RESET to clear.";
    }
    case SENDING:
      return "Waiting for OpenBot to confirm...";
    case SENT: {
      if (!is_open(open, hours)) return "Space marked closed.\nPosted to Slack.";
      return "Open for " + hours_text(to_int(hours, 0)) + ", until ~" + hhmm(to_epoch(closing)) + ".\nPosted to Slack.";
    }
    case FAILED:
      return error_text;
    case CONFIRM_CLOSE:
      return "Press CLOSE again to mark\nthe space closed.\nRESET to cancel.";
    default: {
      if (!known(open, hours)) return "No status from OpenBot yet.\nType hours, then press OPEN.";
      if (!is_open(open, hours)) return "Nobody has said they're in." + by + "\nType hours, then press OPEN.";
      time_t until = to_epoch(closing);
      std::string out = "Until ~" + hhmm(until);
      if (now > 0 && until > 0) {
        if (until > now)
          out += "  (" + duration_text(until - now) + " left)";
        else
          out += "\nTime is up! Type hours + OPEN\nto extend, or CLOSE twice.";
      }
      return out + by;
    }
  }
}

// ---- Sounds (RTTTL, played by the `rtttl` component on the CYD speaker) ----
// Format: name:d=<default length>,o=<default octave>,b=<bpm>:notes
// Note = [length]letter[#][.][octave], p = rest. Edit freely.

// Cheerful hello: C-major arpeggio up to a bright top C, with a little bounce.
inline const char *tune_welcome() { return "welcome:d=16,o=6,b=140:c,e,g,8c7,p,g,4c7"; }
// Short "thanks, got it" when an already-open space is extended.
inline const char *tune_extend() { return "extend:d=16,o=6,b=160:g,p,8c7,e7"; }
// Attention: friendly but insistent ping-ping-PING, twice.
inline const char *tune_attention() { return "attention:d=16,o=6,b=140:a,p,a,p,8e7,4p,a,p,a,p,8e7"; }
// Gentle goodbye: falling phrase settling on a low C.
inline const char *tune_goodbye() { return "goodbye:d=8,o=6,b=120:g,e,c,16p,g5,4c5"; }

// Which chime a status change gets. prev: -1 unknown, 0 closed, 1 open.
inline std::string status_tune(bool now_open, int prev) {
  if (!now_open) return tune_goodbye();
  return prev == 1 ? tune_extend() : tune_welcome();
}

// True when a "time's up" reminder should play now. Reminders run from the
// stated closing time for `window` seconds, one per `every` seconds (first one
// straight away), then stop. rem_closing/rem_slot remember what has played.
inline bool reminder_due(const std::string &open, const std::string &hours, const std::string &closing,
                         time_t now, long every, long window, int64_t &rem_closing, int &rem_slot) {
  if (!is_open(open, hours)) return false;
  time_t until = to_epoch(closing);
  if (until <= 0 || now < until) return false;
  long over = static_cast<long>(now - until);
  if (over >= window) return false;
  if (static_cast<int64_t>(until) != rem_closing) {
    rem_closing = until;
    rem_slot = -1;
  }
  int slot = static_cast<int>(over / every);
  if (slot == rem_slot) return false;
  rem_slot = slot;
  return true;
}

// Button handling. Keys: "0".."9", "O" open, "C" close, "R" reset, "W" wake.
// CLOSE needs two presses: the first asks "Close?", the second posts.
// Mutates the UI globals and says what the YAML should do next.
// While the screen is asleep only WAKE does anything; other buttons just wake
// it, so a bumped button can't post anything.
inline int handle_key(const std::string &key, bool awake, int &ui, std::string &entry, int &requested,
                      std::string &error, int max_hours) {
  if (key == "W") {
    if (ui == SENT || ui == FAILED || ui == CONFIRM_CLOSE) ui = STATUS;
    return A_RENDER;
  }
  if (!awake) return A_RENDER;
  if (ui == SENDING) return A_NONE;

  if (key.size() == 1 && key[0] >= '0' && key[0] <= '9') {
    if (ui != ENTRY) entry.clear();
    if (entry == "0") entry.clear();          // no leading zeros
    if (entry.size() < 2) entry += key;       // max two digits
    ui = ENTRY;
    return A_RENDER;
  }
  if (key == "R") {
    entry.clear();
    ui = STATUS;
    return A_RENDER;
  }
  if (key == "O") {
    if (ui == CONFIRM_CLOSE) {  // changed their mind: cancel the close
      ui = STATUS;
      return A_RENDER;
    }
    int h = to_int(entry, -1);
    if (ui != ENTRY || h < 0) {
      error = "Type the number of hours first,\nthen press OPEN.";
      return A_ERROR;
    }
    if (h == 0) {
      error = "Enter at least 1 hour.\nTo close the space press CLOSE.";
      return A_ERROR;
    }
    if (h > max_hours) {
      error = "Maximum is " + std::to_string(max_hours) + " hours.";
      return A_ERROR;
    }
    entry.clear();
    requested = h;
    return A_SEND;
  }
  if (key == "C") {
    entry.clear();
    if (ui != CONFIRM_CLOSE) {
      ui = CONFIRM_CLOSE;
      return A_RENDER;
    }
    requested = 0;
    return A_SEND;
  }
  return A_NONE;
}

}  // namespace ob

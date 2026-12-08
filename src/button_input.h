#ifndef BUTTON_INPUT_H
#define BUTTON_INPUT_H

#include <Arduino.h>

#include "app_types.h"

namespace ButtonInput
{
// Initialize button pin mode and reset debounce state.
void init(ButtonState &button, uint8_t pin);
// Return BUTTON_PRESS once on a stable press edge, then BUTTON_REPEAT
// periodically while the button stays held, BUTTON_TAP_RELEASE on release
// of a short tap (no repeat reached), otherwise BUTTON_NONE.
ButtonEvent updatePressed(ButtonState &button, unsigned long nowMs);
// Generate short/long press events for a single button.
void updateSelectEvents(ButtonState &button, unsigned long nowMs, bool &shortPress, bool &longPress);
} // namespace ButtonInput

#endif

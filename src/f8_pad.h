#pragma once

#include <windows.h>
#include <Xinput.h>
#include <cstdint>

namespace f8Pad {
enum class Action { None, Open, Close, Up, Down, Left, Right, Previous, Next, Confirm, Favorite };

constexpr WORD up = XINPUT_GAMEPAD_DPAD_UP, down = XINPUT_GAMEPAD_DPAD_DOWN;
constexpr WORD left = XINPUT_GAMEPAD_DPAD_LEFT, right = XINPUT_GAMEPAD_DPAD_RIGHT;
constexpr WORD select = XINPUT_GAMEPAD_A, close = XINPUT_GAMEPAD_B;
constexpr WORD navigation = up | down | left | right | select | close;
constexpr uint64_t openHold = 900, navigationHold = 420;

struct Controls {
    void cancelNavigation() { gesture = repeat = 0; }

    Action update(uint64_t now, WORD buttons, bool trigger, bool available, bool open,
                  WORD openButton, bool canFavorite) {
        if (!available) { *this = {}; return Action::None; }
        const WORD pressed = buttons & ~previous;
        previous = buttons;
        if (open != wasOpen) {
            wasOpen = open;
            openArmed = false;
            cancelNavigation();
            return Action::None;
        }
        if (!open) {
            if (!buttons && !trigger) openArmed = true;
            else if (!openButton || buttons != openButton || trigger) openArmed = false;
            else if (openArmed) {
                if (pressed & openButton) started = now;
                if (now - started >= openHold) {
                    openArmed = false;
                    return Action::Open;
                }
            }
            return Action::None;
        }
        if (pressed & close) return Action::Close;

        const WORD nav = buttons & navigation;
        if (gesture) {
            if (nav == gesture) {
                if (!gestureFired && now - started >= navigationHold) {
                    gestureFired = true;
                    return gestureAction(true);
                }
                return Action::None;
            }
            const Action result = !nav && !gestureFired
                ? gestureAction(now - started >= navigationHold) : Action::None;
            gesture = 0;
            if (result != Action::None) return result;
        }
        if (nav != repeat) repeat = 0;
        if ((nav == up || nav == down) && ((pressed & nav) || (repeat && now >= repeatAt))) {
            repeatAt = now + ((pressed & nav) ? 340 : 95);
            repeat = nav;
            return nav == up ? Action::Up : Action::Down;
        }
        if (nav != left && nav != right && nav != select) return Action::None;
        if (!(pressed & nav)) return Action::None;
        if (nav == select && !canFavorite) return Action::Confirm;
        gesture = nav;
        started = now;
        gestureFired = false;
        return Action::None;
    }

private:
    Action gestureAction(bool held) const {
        if (gesture == left) return held ? Action::Previous : Action::Left;
        if (gesture == right) return held ? Action::Next : Action::Right;
        return held ? Action::Favorite : Action::Confirm;
    }

    WORD previous = 0, gesture = 0, repeat = 0;
    uint64_t started = 0, repeatAt = 0;
    bool wasOpen = false, openArmed = false, gestureFired = false;
};
}

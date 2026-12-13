#include "XInputSource.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <xinput.h>

XInputSource::XInputSource(int userIndex)
    : m_userIndex(userIndex)
{
}

void XInputSource::setUserIndex(int index)
{
    m_userIndex = index;
}

int XInputSource::userIndex() const
{
    return m_userIndex;
}

InputState XInputSource::poll()
{
    InputState state;
    XINPUT_STATE raw{};
    const DWORD result = XInputGetState(static_cast<DWORD>(m_userIndex), &raw);
    if (result != ERROR_SUCCESS) {
        return state; // connected = false
    }

    state.connected = true;
    state.packetNumber = static_cast<int>(raw.dwPacketNumber);

    const WORD buttons = raw.Gamepad.wButtons;
    state.buttons[static_cast<int>(GamepadButton::A)] = (buttons & XINPUT_GAMEPAD_A) != 0;
    state.buttons[static_cast<int>(GamepadButton::B)] = (buttons & XINPUT_GAMEPAD_B) != 0;
    state.buttons[static_cast<int>(GamepadButton::X)] = (buttons & XINPUT_GAMEPAD_X) != 0;
    state.buttons[static_cast<int>(GamepadButton::Y)] = (buttons & XINPUT_GAMEPAD_Y) != 0;
    state.buttons[static_cast<int>(GamepadButton::LeftShoulder)] = (buttons & XINPUT_GAMEPAD_LEFT_SHOULDER) != 0;
    state.buttons[static_cast<int>(GamepadButton::RightShoulder)] = (buttons & XINPUT_GAMEPAD_RIGHT_SHOULDER) != 0;
    state.buttons[static_cast<int>(GamepadButton::Back)] = (buttons & XINPUT_GAMEPAD_BACK) != 0;
    state.buttons[static_cast<int>(GamepadButton::Start)] = (buttons & XINPUT_GAMEPAD_START) != 0;
    state.buttons[static_cast<int>(GamepadButton::LeftThumb)] = (buttons & XINPUT_GAMEPAD_LEFT_THUMB) != 0;
    state.buttons[static_cast<int>(GamepadButton::RightThumb)] = (buttons & XINPUT_GAMEPAD_RIGHT_THUMB) != 0;
    state.buttons[static_cast<int>(GamepadButton::DPadUp)] = (buttons & XINPUT_GAMEPAD_DPAD_UP) != 0;
    state.buttons[static_cast<int>(GamepadButton::DPadDown)] = (buttons & XINPUT_GAMEPAD_DPAD_DOWN) != 0;
    state.buttons[static_cast<int>(GamepadButton::DPadLeft)] = (buttons & XINPUT_GAMEPAD_DPAD_LEFT) != 0;
    state.buttons[static_cast<int>(GamepadButton::DPadRight)] = (buttons & XINPUT_GAMEPAD_DPAD_RIGHT) != 0;

    state.axes[static_cast<int>(Axis::LeftX)] = raw.Gamepad.sThumbLX;
    state.axes[static_cast<int>(Axis::LeftY)] = raw.Gamepad.sThumbLY;
    state.axes[static_cast<int>(Axis::RightX)] = raw.Gamepad.sThumbRX;
    state.axes[static_cast<int>(Axis::RightY)] = raw.Gamepad.sThumbRY;
    state.axes[static_cast<int>(Axis::LeftTrigger)] = raw.Gamepad.bLeftTrigger;
    state.axes[static_cast<int>(Axis::RightTrigger)] = raw.Gamepad.bRightTrigger;

    return state;
}

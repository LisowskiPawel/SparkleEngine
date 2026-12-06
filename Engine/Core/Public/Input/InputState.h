#pragma once

#include "Core/Public/CoreAPI.h"

#include "Keyboard/Key.h"
#include "Keyboard/ModifierFlags.h"
#include "Mouse/MouseButton.h"
#include "Mouse/MousePosition.h"
#include "State/ButtonState.h"

#include <cstddef>
#include <array>
#include <cstdint>
#include <span>

class SPARKLE_CORE_API InputState final
{
public:
	InputState();

	~InputState();

	InputState(const InputState&) = delete;
	InputState& operator=(const InputState&) = delete;

	InputState(InputState&&) noexcept;
	InputState& operator=(InputState&&) noexcept;

	bool IsKeyDown(Key key) const noexcept;
	bool IsKeyPressed(Key key) const noexcept;

	bool IsMouseButtonDown(MouseButton button) const noexcept;

	MousePosition GetMousePosition() const noexcept;

	ModifierFlags GetModifiers() const noexcept;

	// The acquisition owner updates state between observed frames; readers borrow const state.
	void SetKeyState(Key key, ButtonState state) noexcept;
	void SetMouseButtonState(MouseButton button, ButtonState state) noexcept;

	void SetMousePosition(float x, float y) noexcept;

	void SetModifiers(ModifierFlags modifiers) noexcept;
	void BeginFrame() noexcept;
	InputState ExtractPointerState() noexcept;

private:
	ButtonState GetKeyState(Key key) const noexcept;
	ButtonState GetMouseButtonState(MouseButton button) const noexcept;
	static void AdvanceButtonStates(std::span<ButtonState> states) noexcept;

	static constexpr std::size_t kKeyCount = static_cast<std::size_t>(Key::Count);
	static constexpr std::size_t kMouseButtonCount = static_cast<std::size_t>(MouseButton::Count);

	std::array<ButtonState, kKeyCount> m_keyStates{};
	std::array<ButtonState, kMouseButtonCount> m_mouseButtonStates{};

	MousePosition m_mousePosition;

	ModifierFlags m_modifiers = ModifierFlags::None;
};

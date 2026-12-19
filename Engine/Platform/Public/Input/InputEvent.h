#pragma once

#include <cstdint>
#include <variant>

// USB keyboard usages. Name the engine bindings; events retain the full scancode.
enum class Key : std::uint16_t
{
	Unknown = 0,
	A = 4,
	C = 6,
	D = 7,
	E = 8,
	Q = 20,
	S = 22,
	W = 26,
	Escape = 41,
	Space = 44,
	Grave = 53,
	Right = 79,
	Left = 80,
	Down = 81,
	Up = 82,
	LeftShift = 225,
	RightShift = 229,
	Count = 512
};

enum class MouseButton : std::uint8_t
{
	Left,
	Right,
	Middle,
	Count
};

struct MousePosition final
{
	float X = 0.0f;
	float Y = 0.0f;
};

struct MouseDelta final
{
	float X = 0.0f;
	float Y = 0.0f;
};

struct KeyboardEvent final
{
	Key KeyCode = Key::Unknown;
	bool bPressed = false;
	bool bRepeat = false;
};

struct MouseButtonEvent final
{
	MouseButton Button = MouseButton::Left;
	MousePosition Position;
	bool bPressed = false;
};

struct MouseMoveEvent final
{
	MousePosition Position;
	MouseDelta Delta;
};

struct MouseWheelEvent final
{
	float Delta = 0.0f;
	MousePosition Position;
	bool bHorizontal = false;
};

using InputEvent = std::variant<KeyboardEvent, MouseButtonEvent, MouseMoveEvent, MouseWheelEvent>;

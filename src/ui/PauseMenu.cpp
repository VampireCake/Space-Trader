#include "PauseMenu.h"

namespace space
{
	void PauseMenu::rectangle(std::vector<DrawCommand>& commands, double x, double y, double width, double height, std::uint32_t color)
	{
		DrawCommand command;
		command._kind = Primitive::Rectangle;
		command._position = { x, y };
		command._extent = { width, height };
		command._color = color;
		commands.push_back(std::move(command));
	}

	void PauseMenu::line(std::vector<DrawCommand>& commands, Vec2 first, Vec2 second, std::uint32_t color, double width)
	{
		DrawCommand command;
		command._kind = Primitive::Line;
		command._position = first;
		command._extent = second;
		command._color = color;
		command._width = width;
		commands.push_back(std::move(command));
	}

	void PauseMenu::text(std::vector<DrawCommand>& commands, double x, double y, const std::string& value, std::uint32_t color, int size)
	{
		DrawCommand command;
		command._kind = Primitive::Text;
		command._position = { x, y };
		command._text = value;
		command._color = color;
		command._fontSize = size;
		commands.push_back(std::move(command));
	}

	void PauseMenu::button(std::vector<DrawCommand>& commands, std::vector<HitBox>& buttons, double x, double y, double width, const std::string& label, int action, Vec2 mouse, bool active)
	{
		HitBox box{ { x, y }, { width, ButtonHeight }, action };
		std::uint32_t background = active ? colors::Active : (box.contains(mouse) ? colors::Hover : colors::Button);
		rectangle(commands, x, y, width, ButtonHeight, background);
		rectangle(commands, x, y + ButtonHeight - 1.0, width, 1.0, colors::Border);
		text(commands, x + 12.0, y + 7.0, label, colors::Text, 12);
		buttons.push_back(box);
	}

	void PauseMenu::checkbox(std::vector<DrawCommand>& commands, std::vector<HitBox>& buttons, double x, double y, const std::string& label, int action, bool checked, Vec2 mouse)
	{
		HitBox box{ { x, y }, { 250.0, 27.0 }, action };
		rectangle(commands, x, y, 18.0, 18.0, box.contains(mouse) ? colors::Hover : colors::Button);
		line(commands, { x, y + 18.0 }, { x + 18.0, y + 18.0 }, colors::Border);
		if (checked)
		{
			line(commands, { x + 4.0, y + 9.0 }, { x + 8.0, y + 14.0 }, colors::Green, 2.0);
			line(commands, { x + 8.0, y + 14.0 }, { x + 15.0, y + 4.0 }, colors::Green, 2.0);
		}
		text(commands, x + 30.0, y + 2.0, label, colors::Text, 13);
		buttons.push_back(box);
	}

	void PauseMenu::compose(double width, double height, const ViewState& state, std::vector<DrawCommand>& commands, std::vector<HitBox>& buttons)
	{
		rectangle(commands, 0.0, 0.0, width, height, colors::DarkPanel);

		constexpr double panelWidth = 430.0;
		constexpr double panelHeight = 520.0;
		double x = (width - panelWidth) * 0.5;
		double y = (height - panelHeight) * 0.5;
		rectangle(commands, x, y, panelWidth, panelHeight, colors::Panel);
		rectangle(commands, x, y, panelWidth, 3.0, colors::Gold);
		text(commands, x + 34.0, y + 32.0, "SIMULATION PAUSED", colors::Gold, 22);
		text(commands, x + 34.0, y + 64.0, "The world is frozen while this menu is open.", colors::Muted, 12);

		double buttonX = x + 34.0;
		double buttonWidth = panelWidth - 68.0;
		button(commands, buttons, buttonX, y + 87.0, buttonWidth, "Resume", Resume, state._mouse);
		button(commands, buttons, buttonX, y + 125.0, buttonWidth, "Save", Save, state._mouse);
		button(commands, buttons, buttonX, y + 163.0, buttonWidth, "Load", Load, state._mouse);
		button(commands, buttons, buttonX, y + 201.0, buttonWidth, "Exit", ExitGame, state._mouse);
		button(commands, buttons, buttonX, y + 239.0, buttonWidth, "Statistics", Statistics, state._mouse);

		text(commands, buttonX, y + 270.0, "DISPLAY", colors::Gold, 13);
		checkbox(commands, buttons, buttonX, y + 292.0, "Orbits", ToggleOrbits, state._visibility._orbits, state._mouse);
		checkbox(commands, buttons, buttonX, y + 328.0, "Ship names", ToggleShipNames, state._visibility._shipNames, state._mouse);
		checkbox(commands, buttons, buttonX, y + 364.0, "Safe zones", ToggleSafeZones, state._visibility._safeZones, state._mouse);
		checkbox(commands, buttons, buttonX, y + 400.0, "Asteroids", ToggleAsteroids, state._visibility._asteroids, state._mouse);

		text(commands, buttonX, y + 430.0, "SIMULATION SPEED", colors::Gold, 13);
		button(commands, buttons, buttonX, y + 452.0, 110.0, "1x", SimulationSpeed1, state._mouse, state._simulationSpeed == 1);
		button(commands, buttons, buttonX + 121.0, y + 452.0, 110.0, "2x", SimulationSpeed2, state._mouse, state._simulationSpeed == 2);
		button(commands, buttons, buttonX + 242.0, y + 452.0, 110.0, "4x", SimulationSpeed4, state._mouse, state._simulationSpeed == 4);
	}
}

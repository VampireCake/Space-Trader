#pragma once

#include "Scene.h"


namespace space
{
	class PauseMenu final
	{
	public:
		static void compose(double width, double height, const ViewState& state, std::vector<DrawCommand>& commands, std::vector<HitBox>& buttons);

	private:
		static void rectangle(std::vector<DrawCommand>& commands, double x, double y, double width, double height, std::uint32_t color);
		static void line(std::vector<DrawCommand>& commands, Vec2 first, Vec2 second, std::uint32_t color, double width = 1.0);
		static void text(std::vector<DrawCommand>& commands, double x, double y, const std::string& value, std::uint32_t color, int size);
		static void button(std::vector<DrawCommand>& commands, std::vector<HitBox>& buttons, double x, double y, double width, const std::string& label, int action, Vec2 mouse, bool active = false);
		static void checkbox(std::vector<DrawCommand>& commands, std::vector<HitBox>& buttons, double x, double y, const std::string& label, int action, bool checked, Vec2 mouse);
	};
}

/*
 * OldSchoolHack GUI
 *
 * by KN4CK3R https://www.oldschoolhack.me/
 *
 * See license in OSHGui.hpp
 */

#ifndef OSHGUI_DRAWING_THEME_HPP
#define OSHGUI_DRAWING_THEME_HPP

#include "../Application.hpp"
#include "Graphics.hpp"

namespace OSHGui
{
	namespace Drawing
	{
		/**
		 * Shapes that are shared by the controls.
		 */
		namespace Theme
		{
			inline const Color& Get(ThemeColor id) { return Application::Instance().GetStyle().GetColor(id); }
			inline const Color& Border() { return Get(ThemeColor::Border); }
			inline const Color& Accent() { return Get(ThemeColor::Accent); }

			inline Color Shade(const Color &color, float factor)
			{
				return Color(color.GetAlpha(), color.GetRed() * factor, color.GetGreen() * factor, color.GetBlue() * factor);
			}

			inline ColorRectangle AccentGradient() { return ColorRectangle(Accent(), Shade(Accent(), 0.78f)); }

			/** Frame that is one pixel wide */
			inline void DrawFrame(Graphics &g, const Color &color, const PointF &location, const SizeF &size)
			{
				g.FillRectangle(color, location, SizeF(size.Width, 1));
				g.FillRectangle(color, location + PointF(0, size.Height - 1), SizeF(size.Width, 1));
				g.FillRectangle(color, location + PointF(0, 1), SizeF(1, size.Height - 2));
				g.FillRectangle(color, location + PointF(size.Width - 1, 1), SizeF(1, size.Height - 2));
			}

			/** Button, text box and combo box */
			inline void DrawField(Graphics &g, const Color &color, const SizeF &size, bool highlighted = false)
			{
				const auto top = highlighted ? color + Color::FromARGB(0, 5, 5, 3) : color;
				g.FillRectangle(Border(), PointF(0, 0), size);
				g.FillRectangleGradient(ColorRectangle(top, Shade(color, 0.87f)), PointF(1, 1), size - SizeF(2, 2));
			}

			/** Track bar and progress bar, fraction is 0..1. Returns the width of the filled part. */
			inline float DrawBar(Graphics &g, const Color &color, const ColorRectangle &fill, const SizeF &size, float fraction)
			{
				const auto width = static_cast<float>(static_cast<int>((size.Width - 2) * fraction + 0.5f));
				g.FillRectangle(Border(), PointF(0, 0), size);
				g.FillRectangleGradient(ColorRectangle(color, Shade(color, 1.35f)), PointF(1, 1), size - SizeF(2, 2));
				g.FillRectangleGradient(fill, PointF(1, 1), SizeF(width, size.Height - 2));
				return width;
			}

			inline void DrawCheckMark(Graphics &g, const Color &color, const PointF &location, float size, bool checked, bool highlighted)
			{
				g.FillRectangle(Border(), location, SizeF(size, size));
				const auto inner = highlighted ? Shade(color, 1.3f) : color;
				g.FillRectangleGradient(checked ? AccentGradient() : ColorRectangle(inner), location + PointF(1, 1), SizeF(size - 2, size - 2));
			}

			/** Small x that is size pixels wide */
			inline void DrawCross(Graphics &g, const Color &color, const PointF &location, int size)
			{
				for (auto i = 0; i < size; ++i)
				{
					g.FillRectangle(color, location + PointF(i, i), SizeF(1, 1));
					if (i != size - 1 - i)
					{
						g.FillRectangle(color, location + PointF(size - 1 - i, i), SizeF(1, 1));
					}
				}
			}
		}
	}
}

#endif

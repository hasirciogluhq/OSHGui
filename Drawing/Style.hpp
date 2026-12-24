#pragma once

#include <array>
#include <cstddef>
#include <map>

#include "../Exports.hpp"

#include "../Controls/Types.hpp"

#include "Color.hpp"

namespace OSHGui
{
	namespace Drawing
	{
		/**
		 * Colors of the theme. The order is part of the C API.
		 */
		enum class ThemeColor
		{
			Accent,
			Text,
			FieldText,
			Border,
			Window,
			WindowTop,
			WindowFrame,
			WindowOutline,
			Tab,
			TabActive,
			TabOutline,
			Page,
			PageOutline,
			Group,
			GroupOutline,
			Field,
			List,
			Selection,
			CheckBox,
			Bar,
			ScrollBar,
			Count
		};

		class OSHGUI_EXPORT Style
		{
		public:
			struct ControlStyle
			{
				Color ForeColor;
				Color BackColor;
			};

			ControlStyle DefaultColor;

			/**
			 * Creates the default theme.
			 */
			Style();

			/**
			 * Changes a color of the theme and the styles of the controls that use it.
			 */
			void SetColor(ThemeColor id, const Color &color);
			const Color& GetColor(ThemeColor id) const;

			/**
			 * Legt das Farbschema für eine Control Klasse fest.
			 *
			 * \param type
			 * \param style
			 */
			void SetControlStyle(ControlType type, ControlStyle &&style);
			/**
			 * Ruft das Farbschema für eine Control Klasse ab.
			 *
			 * \param controlClass
			 * \return style
			 */
			const ControlStyle& GetControlStyle(ControlType type) const;

		private:
			std::map<ControlType, ControlStyle> controlStyles;
			std::array<Color, static_cast<size_t>(ThemeColor::Count)> colors;
		};
	}
}

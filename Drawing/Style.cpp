#include "Style.hpp"
#include <initializer_list>

namespace OSHGui
{
	namespace Drawing
	{
		Style::Style()
		{
			const uint32_t defaults[] = {
				0xFFCE7388, // Accent
				0xFFCDCDCD, // Text
				0xFFC9C9DA, // FieldText
				0xFF121218, // Border
				0xFF17171E, // Window
				0xFF0F0F17, // WindowTop
				0xFF27272F, // WindowFrame
				0xFF3E3E48, // WindowOutline
				0xFF2F2F38, // Tab
				0xFF37373F, // TabActive
				0xFF383845, // TabOutline
				0xFF202026, // Page
				0xFF404050, // PageOutline
				0xFF1B1B22, // Group
				0xFF33333A, // GroupOutline
				0xFF292933, // Field
				0xFF282832, // List
				0xFF363640, // Selection
				0xFF4B4B56, // CheckBox
				0xFF262630, // Bar
				0xFF404050  // ScrollBar
			};
			static_assert(sizeof(defaults) / sizeof(defaults[0]) == static_cast<size_t>(ThemeColor::Count), "every color needs a default");

			for (size_t i = 0; i < colors.size(); ++i)
			{
				SetColor(static_cast<ThemeColor>(i), Color(defaults[i]));
			}
		}
		//---------------------------------------------------------------------------
		void Style::SetColor(ThemeColor id, const Color &color)
		{
			colors.at(static_cast<size_t>(id)) = color;

			const auto fore = [&](std::initializer_list<ControlType> types) { for (auto type : types) controlStyles[type].ForeColor = color; };
			const auto back = [&](std::initializer_list<ControlType> types) { for (auto type : types) controlStyles[type].BackColor = color; };
			switch (id)
			{
				case ThemeColor::Text:
					fore({ ControlType::Label, ControlType::LinkLabel, ControlType::Button, ControlType::CheckBox, ControlType::RadioButton, ControlType::ColorBar,
						ControlType::Form, ControlType::GroupBox, ControlType::ProgressBar, ControlType::TabControl, ControlType::TabPage, ControlType::TrackBar });
					break;
				case ThemeColor::FieldText:
					fore({ ControlType::ComboBox, ControlType::ListBox, ControlType::ScrollBar, ControlType::TextBox, ControlType::HotkeyControl });
					break;
				case ThemeColor::Window:
					back({ ControlType::Form });
					break;
				case ThemeColor::Page:
					back({ ControlType::TabControl, ControlType::TabPage });
					break;
				case ThemeColor::Group:
					back({ ControlType::GroupBox });
					break;
				case ThemeColor::Field:
					back({ ControlType::Button, ControlType::ComboBox, ControlType::TextBox, ControlType::HotkeyControl });
					break;
				case ThemeColor::List:
					back({ ControlType::ListBox });
					break;
				case ThemeColor::CheckBox:
					back({ ControlType::CheckBox, ControlType::RadioButton });
					break;
				case ThemeColor::Bar:
					back({ ControlType::ProgressBar, ControlType::TrackBar });
					break;
				case ThemeColor::ScrollBar:
					back({ ControlType::ScrollBar });
					break;
				default:
					break;
			}
		}
		//---------------------------------------------------------------------------
		const Color& Style::GetColor(ThemeColor id) const
		{
			return colors.at(static_cast<size_t>(id));
		}
		//---------------------------------------------------------------------------
		void Style::SetControlStyle(ControlType type, Style::ControlStyle &&style)
		{
			controlStyles[type] = std::move(style);
		}
		//---------------------------------------------------------------------------
		const Style::ControlStyle& Style::GetControlStyle(ControlType type) const
		{
			const auto it = controlStyles.find(type);
			if (it == controlStyles.end())
			{
				return DefaultColor;
			}

			return it->second;
		}
		//---------------------------------------------------------------------------
	}
}
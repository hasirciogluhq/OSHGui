/*
 * OldSchoolHack GUI
 *
 * by KN4CK3R https://www.oldschoolhack.me/
 *
 * See license in OSHGui.hpp
 */

#include "RadioButton.hpp"
#include "Label.hpp"
#include "../Drawing/Theme.hpp"
#include "../Misc/Exceptions.hpp"

namespace OSHGui
{
	//---------------------------------------------------------------------------
	//Constructor
	//---------------------------------------------------------------------------
	RadioButton::RadioButton()
	{
		type_ = ControlType::RadioButton;
	}
	//---------------------------------------------------------------------------
	//Getter/Setter
	//---------------------------------------------------------------------------
	void RadioButton::SetChecked(bool checked)
	{
		if (checked_ != checked)
		{
			if (GetParent() != nullptr)
			{
				//uncheck other radiobuttons
				for (auto &control : GetParent()->GetControls())
				{
					if (control->GetType() == ControlType::RadioButton)
					{
						static_cast<RadioButton*>(control)->SetCheckedInternal(false);
					}
				}
			
				SetCheckedInternal(checked);
			}
		}
	}
	//---------------------------------------------------------------------------
	void RadioButton::SetCheckedInternal(bool checked)
	{
		if (checked_ != checked)
		{
			checked_ = checked;
			
			checkedChangedEvent_.Invoke(this);

			Invalidate();
		}
	}
	//---------------------------------------------------------------------------
	void RadioButton::PopulateGeometry()
	{
		using namespace Drawing;

		Graphics g(*geometry_);

		//a rounded check box
		const PointF location = checkBoxLocation_;
		const float size = DefaultCheckBoxSize;
		g.FillRectangle(Theme::Border(), location + PointF(1, 0), SizeF(size - 2, size));
		g.FillRectangle(Theme::Border(), location + PointF(0, 1), SizeF(size, size - 2));
		const auto color = isInside_ ? Theme::Shade(GetBackColor(), 1.3f) : GetBackColor();
		const auto colors = checked_ ? Theme::AccentGradient() : ColorRectangle(color);
		g.FillRectangleGradient(colors, location + PointF(2, 1), SizeF(size - 4, size - 2));
		g.FillRectangleGradient(colors, location + PointF(1, 2), SizeF(1, size - 4));
		g.FillRectangleGradient(colors, location + PointF(size - 2, 2), SizeF(1, size - 4));
	}
	//---------------------------------------------------------------------------
	//Event-Handling
	//---------------------------------------------------------------------------
	void RadioButton::OnMouseClick(const MouseMessage &mouse)
	{
		Control::OnMouseClick(mouse);

		SetChecked(true);
	}
	//---------------------------------------------------------------------------
	bool RadioButton::OnKeyUp(const KeyboardMessage &keyboard)
	{
		if (!Control::OnKeyUp(keyboard))
		{
			if (keyboard.GetKeyCode() == Key::Space)
			{
				SetChecked(true);

				clickEvent_.Invoke(this);
			}
		}

		return true;
	}
	//---------------------------------------------------------------------------
	
}
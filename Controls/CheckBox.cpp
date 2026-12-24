/*
 * OldSchoolHack GUI
 *
 * by KN4CK3R https://www.oldschoolhack.me/
 *
 * See license in OSHGui.hpp
 */

#include "CheckBox.hpp"
#include "Label.hpp"
#include "../Drawing/Theme.hpp"
#include "../Misc/Exceptions.hpp"

namespace OSHGui
{
	//---------------------------------------------------------------------------
	//static attributes
	//---------------------------------------------------------------------------
	const Drawing::PointI CheckBox::DefaultLabelOffset(19, 0);
	//---------------------------------------------------------------------------
	//Constructor
	//---------------------------------------------------------------------------
	CheckBox::CheckBox()
		: checked_(false),
		  label_(new Label())
	{
		type_ = ControlType::CheckBox;
		
		SetSize(DefaultCheckBoxSize, DefaultCheckBoxSize);
		SetAutoSize(true);

		label_->SetLocation(DefaultLabelOffset);
		label_->SetBackColor(Drawing::Color::Empty());

		ApplyStyle(Application::Instance().GetStyle());
	}
	//---------------------------------------------------------------------------
	//Getter/Setter
	//---------------------------------------------------------------------------
	void CheckBox::SetChecked(bool checked)
	{
		if (checked_ != checked)
		{
			checked_ = checked;
			
			checkedChangedEvent_.Invoke(this);

			Invalidate();
		}
	}
	//---------------------------------------------------------------------------
	bool CheckBox::GetChecked() const
	{
		return checked_;
	}
	//---------------------------------------------------------------------------
	void CheckBox::SetText(const Misc::AnsiString &text)
	{
		label_->SetText(text);

		Arrange();
	}
	//---------------------------------------------------------------------------
	void CheckBox::Arrange()
	{
		//box and text are centered vertically
		const auto textHeight = label_->GetHeight();
		const auto height = std::max(textHeight, static_cast<int>(DefaultCheckBoxSize));
		checkBoxLocation_ = Drawing::PointI(0, (height - DefaultCheckBoxSize + 1) / 2);
		label_->SetLocation(Drawing::PointI(DefaultLabelOffset.Left, (height - textHeight) / 2));
		if (autoSize_)
		{
			size_ = Drawing::SizeI(DefaultLabelOffset.Left + label_->GetWidth(), height);
		}

		Invalidate();
	}
	//---------------------------------------------------------------------------
	const Misc::AnsiString& CheckBox::GetText() const
	{
		return label_->GetText();
	}
	//---------------------------------------------------------------------------
	void CheckBox::SetFont(const Drawing::FontPtr &font)
	{
		Control::SetFont(font);

		label_->SetFont(font);

		Arrange();
	}
	//---------------------------------------------------------------------------
	void CheckBox::SetForeColor(const Drawing::Color &color)
	{
		Control::SetForeColor(color);

		label_->SetForeColor(color);
	}
	//---------------------------------------------------------------------------
	CheckedChangedEvent& CheckBox::GetCheckedChangedEvent()
	{
		return checkedChangedEvent_;
	}
	//---------------------------------------------------------------------------
	//Runtime-Functions
	//---------------------------------------------------------------------------
	void CheckBox::CalculateAbsoluteLocation()
	{
		Control::CalculateAbsoluteLocation();

		checkBoxAbsoluteLocation_ = absoluteLocation_ + checkBoxLocation_;

		label_->SetParent(this);
	}
	//---------------------------------------------------------------------------
	void CheckBox::DrawSelf(Drawing::RenderContext &context)
	{
		Control::DrawSelf(context);

		label_->Render();
	}
	//---------------------------------------------------------------------------
	void CheckBox::PopulateGeometry()
	{
		using namespace Drawing;

		Graphics g(*geometry_);

		Theme::DrawCheckMark(g, GetBackColor(), checkBoxLocation_, DefaultCheckBoxSize, checked_, isInside_);
	}
	//---------------------------------------------------------------------------
	//Event-Handling
	//---------------------------------------------------------------------------
	void CheckBox::OnMouseClick(const MouseMessage &mouse)
	{
		Control::OnMouseClick(mouse);

		SetChecked(!GetChecked());
	}
	//---------------------------------------------------------------------------
	bool CheckBox::OnKeyUp(const KeyboardMessage &keyboard)
	{
		if (!Control::OnKeyUp(keyboard))
		{
			if (keyboard.GetKeyCode() == Key::Space)
			{
				SetChecked(!GetChecked());
			}
		}

		return true;
	}
	//---------------------------------------------------------------------------
}
/*
 * OldSchoolHack GUI
 *
 * by KN4CK3R https://www.oldschoolhack.me/
 *
 * See license in OSHGui.hpp
 */

#include "ColorButton.hpp"
#include "../Drawing/Theme.hpp"

namespace OSHGui
{
	//---------------------------------------------------------------------------
	//Constructor
	//---------------------------------------------------------------------------
	ColorButton::ColorButton()
		: picker_(new ColorPicker())
	{
		type_ = ControlType::ColorButton;

		//the picker has the focus while it is open
		isFocusable_ = false;

		picker_->SetVisible(false);
		picker_->GetColorChangedEvent() += ColorChangedEventHandler([this](Control*, const Drawing::Color&)
		{
			Invalidate();
		});
		picker_->GetFocusLostEvent() += FocusLostEventHandler([this](Control*, Control*)
		{
			picker_->SetVisible(false);
		});
		AddSubControl(picker_);

		SetSize(Drawing::SizeI(16, 9));

		ApplyStyle(Application::Instance().GetStyle());
	}
	//---------------------------------------------------------------------------
	//Getter/Setter
	//---------------------------------------------------------------------------
	void ColorButton::SetColor(const Drawing::Color &color)
	{
		picker_->SetColor(color);
	}
	//---------------------------------------------------------------------------
	const Drawing::Color& ColorButton::GetColor() const
	{
		return picker_->GetColor();
	}
	//---------------------------------------------------------------------------
	ColorChangedEvent& ColorButton::GetColorChangedEvent()
	{
		return picker_->GetColorChangedEvent();
	}
	//---------------------------------------------------------------------------
	void ColorButton::SetSize(const Drawing::SizeI &size)
	{
		Control::SetSize(size);

		picker_->SetLocation(Drawing::PointI(0, size.Height + 2));
	}
	//---------------------------------------------------------------------------
	bool ColorButton::GetIsFocused() const
	{
		//focused controls are drawn above the others
		return Control::GetIsFocused() || picker_->GetIsFocused();
	}
	//---------------------------------------------------------------------------
	//Runtime-Functions
	//---------------------------------------------------------------------------
	void ColorButton::DrawSelf(Drawing::RenderContext &context)
	{
		Control::DrawSelf(context);

		picker_->Render();
	}
	//---------------------------------------------------------------------------
	void ColorButton::PopulateGeometry()
	{
		using namespace Drawing;

		Graphics g(*geometry_);

		g.FillRectangle(Theme::Border(), PointF(0, 0), GetSize());
		g.FillRectangleGradient(ColorRectangle(Theme::Shade(GetColor(), 0.85f), Theme::Shade(GetColor(), 0.56f)), PointF(1, 1), GetSize() - SizeF(2, 2));
	}
	//---------------------------------------------------------------------------
	//Event-Handling
	//---------------------------------------------------------------------------
	void ColorButton::OnMouseClick(const MouseMessage &mouse)
	{
		Control::OnMouseClick(mouse);

		if (picker_->GetVisible())
		{
			picker_->SetVisible(false);
		}
		else
		{
			picker_->SetVisible(true);
			picker_->Focus();
		}
	}
	//---------------------------------------------------------------------------
}

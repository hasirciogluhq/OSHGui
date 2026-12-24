/*
 * OldSchoolHack GUI
 *
 * by KN4CK3R https://www.oldschoolhack.me/
 *
 * See license in OSHGui.hpp
 */

#include "GroupBox.hpp"
#include "../Misc/Exceptions.hpp"
#include "Label.hpp"
#include "../Drawing/Theme.hpp"

namespace OSHGui
{
	//---------------------------------------------------------------------------
	//Constructor
	//---------------------------------------------------------------------------
	GroupBox::GroupBox()
	{
		type_ = ControlType::GroupBox;

		captionLabel_ = new Label();
		captionLabel_->SetFont(Application::Instance().GetBoldFont());
		captionLabel_->SetLocation(Drawing::PointI(15, 0));
		captionLabel_->SetBackColor(Drawing::Color::Empty());
		AddSubControl(captionLabel_);

		containerPanel_ = new Panel();
		containerPanel_->SetLocation(Drawing::PointI(3, 10));
		containerPanel_->SetBackColor(Drawing::Color::Empty());
		AddSubControl(containerPanel_);

		ApplyStyle(Application::Instance().GetStyle());

		canRaiseEvents_ = false;
	}
	//---------------------------------------------------------------------------
	//Getter/Setter
	//---------------------------------------------------------------------------
	void GroupBox::SetSize(const Drawing::SizeI &size)
	{
		Control::SetSize(size);

		containerPanel_->SetSize(size.InflateEx(-3 * 2, -3 * 2 - 10));
	}
	//---------------------------------------------------------------------------
	void GroupBox::SetText(const Misc::AnsiString &text)
	{
		captionLabel_->SetText(text);

		Invalidate();
	}
	//---------------------------------------------------------------------------
	const Misc::AnsiString& GroupBox::GetText() const
	{
		return captionLabel_->GetText();
	}
	//---------------------------------------------------------------------------
	void GroupBox::SetFont(const Drawing::FontPtr &font)
	{
		Control::SetFont(font);

		captionLabel_->SetFont(font);
	}
	//---------------------------------------------------------------------------
	void GroupBox::SetForeColor(const Drawing::Color &color)
	{
		Control::SetForeColor(color);

		captionLabel_->SetForeColor(color);
	}
	//---------------------------------------------------------------------------
	const std::deque<Control*>& GroupBox::GetControls() const
	{
		return containerPanel_->GetControls();
	}
	//---------------------------------------------------------------------------
	//Runtime-Functions
	//---------------------------------------------------------------------------
	void GroupBox::AddControl(Control *control)
	{
		containerPanel_->AddControl(control);
	}
	//---------------------------------------------------------------------------
	void GroupBox::RemoveControl(Control *control)
	{
		containerPanel_->RemoveControl(control);
	}
	//---------------------------------------------------------------------------
	void GroupBox::DrawSelf(Drawing::RenderContext &context)
	{
		Control::DrawSelf(context);

		captionLabel_->Render();
		containerPanel_->Render();
	}
	//---------------------------------------------------------------------------
	void GroupBox::PopulateGeometry()
	{
		using namespace Drawing;
		
		Graphics g(*geometry_);

		if (GetBackColor().GetAlpha() > 0)
		{
			g.FillRectangle(GetBackColor(), PointF(2, 7), GetSize() - SizeF(4, 9));
		}

		//two nested frames with a gap for the caption
		const float gapStart = captionLabel_->GetLeft() - 4;
		const float gapEnd = captionLabel_->GetText().empty() ? gapStart : captionLabel_->GetRight() + 4;
		const Color colors[] = { Theme::Border(), Theme::Get(ThemeColor::GroupOutline) };
		for (auto i = 0; i < 2; ++i)
		{
			const float top = 5 + i;
			const float width = GetWidth() - i * 2;
			const float height = GetHeight() - top - i;
			g.FillRectangle(colors[i], PointF(i, top), SizeF(gapStart - i, 1));
			g.FillRectangle(colors[i], PointF(gapEnd, top), SizeF(GetWidth() - i - gapEnd, 1));
			g.FillRectangle(colors[i], PointF(i, top), SizeF(1, height));
			g.FillRectangle(colors[i], PointF(i + width - 1, top), SizeF(1, height));
			g.FillRectangle(colors[i], PointF(i, top + height - 1), SizeF(width, 1));
		}
	}
	//---------------------------------------------------------------------------
}

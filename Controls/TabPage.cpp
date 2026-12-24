/*
 * OldSchoolHack GUI
 *
 * by KN4CK3R https://www.oldschoolhack.me/
 *
 * See license in OSHGui.hpp
 */

#include "TabPage.hpp"
#include "TabControl.hpp"
#include "../Drawing/Theme.hpp"
#include "../Misc/Exceptions.hpp"

namespace OSHGui
{
	//---------------------------------------------------------------------------
	//Constructor
	//---------------------------------------------------------------------------
	TabPage::TabPage()
		: button_(nullptr)
	{
		type_ = ControlType::TabPage;
	
		containerPanel_ = new Panel();
		containerPanel_->SetLocation(Drawing::PointI(2, 2));
		containerPanel_->SetBackColor(Drawing::Color::Empty());
		AddSubControl(containerPanel_);
		
		//ApplyStyle(Application::Instance().GetStyle());
	}
	//---------------------------------------------------------------------------
	//Getter/Setter
	//---------------------------------------------------------------------------
	void TabPage::SetSize(const Drawing::SizeI &size)
	{
		Control::SetSize(size);

		containerPanel_->SetSize(size.InflateEx(-4, -4));
	}
	//---------------------------------------------------------------------------
	void TabPage::SetParent(Control *parent)
	{
		#ifndef OSHGUI_DONTUSEEXCEPTIONS
		if (parent == nullptr)
		{
			throw Misc::ArgumentNullException("parent");
		}
		if (parent->GetType() != ControlType::TabControl)
		{
			throw Misc::ArgumentException("parent");
		}
		#endif
	
		Panel::SetParent(parent);
	}
	//---------------------------------------------------------------------------
	void TabPage::SetText(const Misc::AnsiString &text)
	{
		if (button_)
		{
			button_->SetText(text);
		}

		text_ = text;

		Invalidate();
	}
	//---------------------------------------------------------------------------
	const Misc::AnsiString& TabPage::GetText() const
	{
		return text_;
	}
	//---------------------------------------------------------------------------
	const std::deque<Control*>& TabPage::GetControls() const
	{
		return containerPanel_->GetControls();
	}
	//---------------------------------------------------------------------------
	//Runtime-Functions
	//---------------------------------------------------------------------------
	void TabPage::AddControl(Control *control)
	{
		containerPanel_->AddControl(control);
	}
	//---------------------------------------------------------------------------
	void TabPage::RemoveControl(Control *control)
	{
		containerPanel_->RemoveControl(control);
	}
	//---------------------------------------------------------------------------
	void TabPage::DrawSelf(Drawing::RenderContext &context)
	{
		Control::DrawSelf(context);

		containerPanel_->Render();
	}
	//---------------------------------------------------------------------------
	void TabPage::PopulateGeometry()
	{
		using namespace Drawing;

		Graphics g(*geometry_);

		//tabs inside of a group or an other page have no box
		if (!static_cast<TabControl*>(parent_)->IsNested())
		{
			g.FillRectangle(Theme::Get(ThemeColor::PageOutline), PointF(0, 0), GetSize());
			g.FillRectangle(parent_->GetBackColor(), PointF(1, 1), GetSize() - SizeF(2, 2));
		}
		else
		{
			g.FillRectangle(Theme::Shade(Theme::Get(ThemeColor::PageOutline), 0.93f), PointF(0, 0), SizeF(GetWidth(), 1));
		}

	}
	//---------------------------------------------------------------------------
}

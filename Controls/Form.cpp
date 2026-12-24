/*
 * OldSchoolHack GUI
 *
 * by KN4CK3R https://www.oldschoolhack.me/
 *
 * See license in OSHGui.hpp
 */

#include "Form.hpp"
#include "../Application.hpp"
#include "../FormManager.hpp"
#include "../Misc/Exceptions.hpp"
#include "Label.hpp"
#include "Panel.hpp"
#include <algorithm>
#include "../Drawing/Theme.hpp"

namespace OSHGui
{
	//---------------------------------------------------------------------------
	//static attributes
	//---------------------------------------------------------------------------
	const Drawing::PointI Form::DefaultLocation(50, 50);
	const Drawing::SizeI Form::DefaultSize(300, 300);
	//---------------------------------------------------------------------------
	//Constructor
	//---------------------------------------------------------------------------
	Form::Form()
		: isModal_(false),
		  dialogResult_(DialogResult::None)
	{
		type_ = ControlType::Form;
		
		parent_ = nullptr;//this;
		isVisible_ = false;
		isEnabled_ = false;
		isFocusable_ = true;

		captionBar_ = new CaptionBar();
		captionBar_->SetLocation(Drawing::PointI(0, 0));
		AddSubControl(captionBar_);

		containerPanel_ = new Panel();
		containerPanel_->SetBackColor(Drawing::Color::Empty());
		AddSubControl(containerPanel_);

		SetLocation(DefaultLocation);
		SetSize(DefaultSize);

		ApplyStyle(Application::Instance().GetStyle());
	}
	//---------------------------------------------------------------------------
	//Getter/Setter
	//---------------------------------------------------------------------------
	void Form::SetSize(const Drawing::SizeI &size)
	{
		Control::SetSize(size);

		captionBar_->SetSize(size);

		const auto top = captionBar_->GetHeight();
		containerPanel_->SetLocation(Drawing::PointI(DefaultBorderPadding, top));
		containerPanel_->SetSize(size.InflateEx(-DefaultBorderPadding * 2, -DefaultBorderPadding - top));
	}
	//---------------------------------------------------------------------------
	void Form::SetText(const Misc::AnsiString &text)
	{
		captionBar_->SetText(text);

		//without a title there is no caption bar
		SetSize(GetSize());
	}
	//---------------------------------------------------------------------------
	const Misc::AnsiString& Form::GetText() const
	{
		return captionBar_->GetText();
	}
	//---------------------------------------------------------------------------
	void Form::SetForeColor(const Drawing::Color &color)
	{
		Control::SetForeColor(color);

		captionBar_->SetForeColor(color);
	}
	//---------------------------------------------------------------------------
	const std::deque<Control*>& Form::GetControls() const
	{
		return containerPanel_->GetControls();
	}
	//---------------------------------------------------------------------------
	void Form::SetDialogResult(DialogResult result)
	{
		dialogResult_ = result;
	}
	//---------------------------------------------------------------------------
	DialogResult Form::GetDialogResult() const
	{
		return dialogResult_;
	}
	//---------------------------------------------------------------------------
	FormClosingEvent& Form::GetFormClosingEvent()
	{
		return formClosingEvent_;
	}
	//---------------------------------------------------------------------------
	bool Form::IsModal() const
	{
		return isModal_;
	}
	//---------------------------------------------------------------------------
	//Runtime-Functions
	//---------------------------------------------------------------------------
	void Form::AddControl(Control *control)
	{
		containerPanel_->AddControl(control);
	}
	//---------------------------------------------------------------------------
	void Form::RemoveControl(Control* control)
	{
		containerPanel_->RemoveControl(control);
	}
	//---------------------------------------------------------------------------
	void Form::Show(const std::shared_ptr<Form> &instance)
	{
		instance_ = std::weak_ptr<Form>(instance);
	
		Application::Instance().formManager_.RegisterForm(instance);

		isVisible_ = true;
		isEnabled_ = true;

		CalculateAbsoluteLocation();
	}
	//---------------------------------------------------------------------------
	void Form::ShowDialog(const std::shared_ptr<Form> &instance)
	{
		ShowDialog(instance, std::function<void()>());
	}
	//---------------------------------------------------------------------------
	void Form::ShowDialog(const std::shared_ptr<Form> &instance, const std::function<void()> &closeFunction)
	{
		isModal_ = true;

		instance_ = std::weak_ptr<Form>(instance);
	
		Application::Instance().formManager_.RegisterForm(instance_.lock(), closeFunction);

		isVisible_ = true;
		isEnabled_ = true;

		CalculateAbsoluteLocation();
	}
	//---------------------------------------------------------------------------
	void Form::Close()
	{
		bool canClose = true;
		formClosingEvent_.Invoke(this, canClose);
		if (canClose)
		{
			Application::Instance().formManager_.UnregisterForm(instance_.lock());
		}
	}
	//---------------------------------------------------------------------------
	void Form::DrawSelf(Drawing::RenderContext &context)
	{
		Control::DrawSelf(context);

		captionBar_->Render();
		containerPanel_->Render();
	}
	//---------------------------------------------------------------------------
	void Form::PopulateGeometry()
	{
		using namespace Drawing;

		Graphics g(*geometry_);

		const SizeF size = GetSize();
		const auto outline = Theme::Get(ThemeColor::WindowOutline);
		const auto top = Theme::Get(ThemeColor::WindowTop);
		const auto inset = [&](float border) { return size - SizeF(border * 2, border * 2); };
		Theme::DrawFrame(g, GetBackColor(), PointF(0, 0), size);
		Theme::DrawFrame(g, outline, PointF(1, 1), inset(1));
		for (auto i = 2; i < 6; ++i)
		{
			Theme::DrawFrame(g, Theme::Get(ThemeColor::WindowFrame), PointF(i, i), inset(i));
		}
		Theme::DrawFrame(g, outline, PointF(6, 6), inset(6));
		Theme::DrawFrame(g, top, PointF(7, 7), inset(7));

		const auto fade = std::min(40.0f, size.Height - 16);
		g.FillRectangleGradient(ColorRectangle(top, GetBackColor()), PointF(8, 8), SizeF(size.Width - 16, fade));
		g.FillRectangle(GetBackColor(), PointF(8, 8 + fade), SizeF(size.Width - 16, size.Height - 16 - fade));
		g.FillRectangle(Theme::Accent(), PointF(8, 8), SizeF(size.Width - 16, 2));
	}
	//---------------------------------------------------------------------------
	//Form::Captionbar::Button
	//---------------------------------------------------------------------------
	const Drawing::SizeI Form::CaptionBar::CaptionBarButton::DefaultSize(17, 17);
	const Drawing::PointI Form::CaptionBar::CaptionBarButton::DefaultCrossOffset(5, 5);
	//---------------------------------------------------------------------------
	Form::CaptionBar::CaptionBarButton::CaptionBarButton()
	{
		isFocusable_ = false;

		SetSize(DefaultSize);
	}
	//---------------------------------------------------------------------------
	void Form::CaptionBar::CaptionBarButton::CalculateAbsoluteLocation()
	{
		Control::CalculateAbsoluteLocation();

		crossAbsoluteLocation_ = absoluteLocation_ + DefaultCrossOffset;

		geometry_->SetTranslation(Drawing::Vector(crossAbsoluteLocation_.X, crossAbsoluteLocation_.Y, 0.0f));
	}
	//---------------------------------------------------------------------------
	void Form::CaptionBar::CaptionBarButton::OnMouseUp(const MouseMessage &mouse)
	{
		Control::OnMouseUp(mouse);

		auto owner = static_cast<Form*>(parent_->GetParent());
		owner->Close();
	}
	//---------------------------------------------------------------------------
	void Form::CaptionBar::CaptionBarButton::PopulateGeometry()
	{
		using namespace Drawing;

		Graphics g(*geometry_);

		const auto color = GetParent()->GetForeColor();

		Theme::DrawCross(g, color, PointF(0, 0), 7);

	}
	//---------------------------------------------------------------------------
	//Form::Captionbar
	//---------------------------------------------------------------------------
	const Drawing::PointI Form::CaptionBar::DefaultTitleOffset(16, 13);
	//---------------------------------------------------------------------------
	Form::CaptionBar::CaptionBar()
	{
		isFocusable_ = false;
		drag_ = false;

		titleLabel_ = new Label();
		titleLabel_->SetFont(Application::Instance().GetBoldFont());
		titleLabel_->SetLocation(DefaultTitleOffset);
		titleLabel_->SetBackColor(Drawing::Color::Empty());

		AddSubControl(titleLabel_);

		closeButton_ = new CaptionBarButton();
		closeButton_->SetBackColor(Drawing::Color::Empty());
		
		AddSubControl(closeButton_);
	}
	//---------------------------------------------------------------------------
	void Form::CaptionBar::SetSize(const Drawing::SizeI &size)
	{
		const auto hasTitle = !GetText().empty();

		Control::SetSize(Drawing::SizeI(size.Width, hasTitle ? DefaultCaptionBarHeight : EmptyCaptionBarHeight));

		titleLabel_->SetVisible(hasTitle);
		closeButton_->SetVisible(hasTitle);
		closeButton_->SetLocation(Drawing::PointI(size.Width - CaptionBarButton::DefaultSize.Width - DefaultButtonPadding, 11));
	}
	//---------------------------------------------------------------------------
	void Form::CaptionBar::SetText(const Misc::AnsiString &text)
	{
		titleLabel_->SetText(text);
	}
	//---------------------------------------------------------------------------
	const Misc::AnsiString& Form::CaptionBar::GetText() const
	{
		return titleLabel_->GetText();
	}
	//---------------------------------------------------------------------------
	void Form::CaptionBar::SetForeColor(const Drawing::Color &color)
	{
		Control::SetForeColor(color);

		closeButton_->SetForeColor(color);
		titleLabel_->SetForeColor(color);
	}
	//---------------------------------------------------------------------------
	void Form::CaptionBar::DrawSelf(Drawing::RenderContext &context)
	{
		Control::DrawSelf(context);

		titleLabel_->Render();
		closeButton_->Render();
	}
	//---------------------------------------------------------------------------
	void Form::CaptionBar::OnMouseDown(const MouseMessage &mouse)
	{
		Control::OnMouseDown(mouse);

		drag_ = true;
		OnGotMouseCapture();
		dragStart_ = mouse.GetLocation();
	}
	//---------------------------------------------------------------------------
	void Form::CaptionBar::OnMouseMove(const MouseMessage &mouse)
	{
		Control::OnMouseMove(mouse);
		
		if (drag_)
		{
			GetParent()->SetLocation(GetParent()->GetLocation() + (mouse.GetLocation() - dragStart_));
			dragStart_ = mouse.GetLocation();
		}
	}
	//---------------------------------------------------------------------------
	void Form::CaptionBar::OnMouseUp(const MouseMessage &mouse)
	{
		Control::OnMouseUp(mouse);

		if (drag_)
		{
			drag_ = false;
			OnLostMouseCapture();
		}
	}
	//---------------------------------------------------------------------------
}

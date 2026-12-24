/*
 * OldSchoolHack GUI
 *
 * by KN4CK3R https://www.oldschoolhack.me/
 *
 * See license in OSHGui.hpp
 */

#include "Button.hpp"
#include "../Drawing/Image.hpp"
#include "../Misc/Exceptions.hpp"
#include <algorithm>

namespace OSHGui
{
	//---------------------------------------------------------------------------
	//static attributes
	//---------------------------------------------------------------------------
	const Drawing::SizeI Button::DefaultSize(92, 24);
	const Drawing::PointI Button::DefaultLabelOffset(6, 5);
	//---------------------------------------------------------------------------
	//Constructor
	//---------------------------------------------------------------------------
	Button::Button()
		: label_(new Label())
	{
		type_ = ControlType::Button;

		label_->SetLocation(DefaultLabelOffset);
		label_->SetBackColor(Drawing::Color::Empty());

		SetSize(DefaultSize);
		
		ApplyStyle(Application::Instance().GetStyle());
	}
	//---------------------------------------------------------------------------
	//Getter/Setter
	//---------------------------------------------------------------------------
	void Button::SetAutoSize(bool autoSize)
	{
		Control::SetAutoSize(autoSize);

		label_->SetAutoSize(autoSize);
	}
	//---------------------------------------------------------------------------
	void Button::SetSize(const Drawing::SizeI &size)
	{
		Control::SetSize(size);

		CalculateLabelLocation();
	}
	//---------------------------------------------------------------------------
	void Button::SetText(const Misc::AnsiString &text)
	{
		label_->SetText(text);
		if (autoSize_)
		{
			SetSize(label_->GetSize().InflateEx(DefaultLabelOffset.Left * 2, DefaultLabelOffset.Top * 2));
		}

		CalculateLabelLocation();
	}
	//---------------------------------------------------------------------------
	const Misc::AnsiString& Button::GetText() const
	{
		return label_->GetText();
	}
	//---------------------------------------------------------------------------
	void Button::SetImage(const Drawing::ImagePtr &image)
	{
		image_ = image;

		CalculateLabelLocation();

		Invalidate();
	}
	//---------------------------------------------------------------------------
	const Drawing::ImagePtr& Button::GetImage() const
	{
		return image_;
	}
	//---------------------------------------------------------------------------
	Drawing::SizeF Button::GetImageSize() const
	{
		if (!image_ || image_->GetSize().Width <= 0.0f || image_->GetSize().Height <= 0.0f)
		{
			return Drawing::SizeF(0.0f, 0.0f);
		}

		const auto &size = image_->GetSize();
		const auto scale = std::min(1.0f, std::max(1.0f, GetHeight() - DefaultImagePadding * 2.0f) / size.Height);
		return Drawing::SizeF(size.Width * scale, size.Height * scale);
	}
	//---------------------------------------------------------------------------
	void Button::SetFont(const Drawing::FontPtr &font)
	{
		Control::SetFont(font);

		label_->SetFont(font);
		if (autoSize_)
		{
			SetSize(label_->GetSize().InflateEx(DefaultLabelOffset.Left * 2, DefaultLabelOffset.Top * 2));
		}
	}
	//---------------------------------------------------------------------------
	void Button::SetForeColor(const Drawing::Color &color)
	{
		Control::SetForeColor(color);

		label_->SetForeColor(color);
	}
	//---------------------------------------------------------------------------
	//Runtime-Functions
	//---------------------------------------------------------------------------
	void Button::CalculateAbsoluteLocation()
	{
		Control::CalculateAbsoluteLocation();

		label_->SetParent(this);
	}
	//---------------------------------------------------------------------------
	void Button::CalculateLabelLocation()
	{
		//icon and text are centered together
		const auto imageWidth = image_ ? GetImageSize().Width + DefaultImagePadding : 0.0f;
		label_->SetLocation(Drawing::PointI((GetSize().Width - label_->GetSize().Width + imageWidth) / 2.f, GetSize().Height / 2.f - label_->GetSize().Height / 2.f));
	}
	//---------------------------------------------------------------------------
	void Button::DrawSelf(Drawing::RenderContext &context)
	{
		Control::DrawSelf(context);

		label_->Render();
	}
	//---------------------------------------------------------------------------
	void Button::PopulateGeometry()
	{
		using namespace Drawing;

		Graphics g(*geometry_);

		auto tempColor = GetBackColor();
		if ((isFocused_ || isInside_) && !(isFocused_ && isClicked_))
		{
			tempColor = tempColor + GetMouseOverFocusColor();
		}

		auto color = tempColor + Color::FromARGB(0, 10, 10, 10);
		g.FillRectangle(color, RectangleF(PointF(1, 0), GetSize() - SizeF(2, 1)));
		g.FillRectangle(color, RectangleF(PointF(0, 1), GetSize() - SizeF(0, 3)));
		color = tempColor - Color::FromARGB(0, 50, 50, 50);
		g.FillRectangle(color, RectangleF(PointF(1, GetHeight() - 2), SizeF(GetWidth() - 2, 2)));
		g.FillRectangle(color, RectangleF(PointF(GetWidth() - 1, 1), SizeF(1, GetHeight() - 2)));

		const ColorRectangle colors(tempColor, GetBackColor() - Color::FromARGB(0, 20, 20, 20));
		g.FillRectangleGradient(colors, RectangleF(PointF(1, 2), GetSize() - SizeF(2, 4)));
		g.FillRectangleGradient(colors, RectangleF(PointF(2, 1), GetSize() - SizeF(4, 2)));

		if (image_)
		{
			const auto size = GetImageSize();
			g.DrawImage(image_, Color::White(), RectangleF(PointF(label_->GetLeft() - DefaultImagePadding - size.Width, (GetHeight() - size.Height) / 2.0f), size));
		}
	}
	//---------------------------------------------------------------------------
	//Event-Handling
	//---------------------------------------------------------------------------
	bool Button::OnKeyUp(const KeyboardMessage &keyboard)
	{
		if (!Control::OnKeyUp(keyboard))
		{
			if (keyboard.GetKeyCode() == Key::Return)
			{
				clickEvent_.Invoke(this);
			}
		}

		return true;
	}
	//---------------------------------------------------------------------------
}

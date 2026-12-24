/*
 * OldSchoolHack GUI
 *
 * by KN4CK3R https://www.oldschoolhack.me/
 *
 * See license in OSHGui.hpp
 */

#include "TrackBar.hpp"
#include "../Drawing/Theme.hpp"
#include "../Misc/Exceptions.hpp"
#include <algorithm>

namespace OSHGui
{
	//---------------------------------------------------------------------------
	//static attributes
	//---------------------------------------------------------------------------
	const Drawing::SizeI TrackBar::DefaultSize(160, 16);
	//---------------------------------------------------------------------------
	//Constructor
	//---------------------------------------------------------------------------
	TrackBar::TrackBar()
		: drag_(false),
		  minimum_(1),
		  maximum_(10),
		  value_(0),
		  tickFrequency_(1)
	{
		type_ = ControlType::TrackBar;
	
		SetSize(DefaultSize);

		ApplyStyle(Application::Instance().GetStyle());
	}
	//---------------------------------------------------------------------------
	//Getter/Setter
	//---------------------------------------------------------------------------
	void TrackBar::SetSize(const Drawing::SizeI &size)
	{
		Control::SetSize(Drawing::SizeI(size.Width, std::max(size.Height, static_cast<int>(BarHeight))));
	}
	//---------------------------------------------------------------------------
	void TrackBar::SetSuffix(const Misc::AnsiString &suffix)
	{
		suffix_ = suffix;

		Invalidate();
	}
	//---------------------------------------------------------------------------
	const Misc::AnsiString& TrackBar::GetSuffix() const
	{
		return suffix_;
	}
	//---------------------------------------------------------------------------
	void TrackBar::SetMinimum(int minimum)
	{
		minimum_ = minimum;
		
		SetValueInternal(value_);
	}
	//---------------------------------------------------------------------------
	int TrackBar::GetMinimum() const
	{
		return minimum_;
	}
	//---------------------------------------------------------------------------
	void TrackBar::SetMaximum(int maximum)
	{
		maximum_ = maximum;
		
		SetValueInternal(value_);
	}
	//---------------------------------------------------------------------------
	int TrackBar::GetMaximum() const
	{
		return maximum_;
	}
	//---------------------------------------------------------------------------
	void TrackBar::SetTickFrequency(int tickFrequency)
	{
		tickFrequency_ = tickFrequency;
		
		SetValueInternal(value_);
	}
	//---------------------------------------------------------------------------
	int TrackBar::GetTickFrequency() const
	{
		return tickFrequency_;
	}
	//---------------------------------------------------------------------------
	void TrackBar::SetValue(int value)
	{
		SetValueInternal(value - minimum_);
	}
	//---------------------------------------------------------------------------
	int TrackBar::GetValue() const
	{
		return value_ + minimum_;
	}
	//---------------------------------------------------------------------------
	ValueChangedEvent& TrackBar::GetValueChangedEvent()
	{
		return valueChangedEvent_;
	}
	//---------------------------------------------------------------------------
	//Runtime-Functions
	//---------------------------------------------------------------------------
	void TrackBar::SetValueInternal(int value)
	{
		value = std::max(0, std::min(value, maximum_ - minimum_));

		Invalidate();

		if (value_ != value)
		{
			value_ = value;

			valueChangedEvent_.Invoke(this);
		}
	}
	//---------------------------------------------------------------------------
	void TrackBar::PopulateGeometry()
	{
		using namespace Drawing;

		Graphics g(*geometry_);

		const auto fraction = maximum_ > minimum_ ? static_cast<float>(value_) / (maximum_ - minimum_) : 0.0f;
		const auto width = Theme::DrawBar(g, GetBackColor(), Theme::AccentGradient(), SizeF(GetWidth(), BarHeight), fraction);

		//the value is centered on the end of the bar
		const auto font = font_ ? font_ : Application::Instance().GetBoldFont();
		const auto text = std::to_string(GetValue()) + suffix_;
		const PointF location(static_cast<float>(static_cast<int>(1 + width - font->GetTextExtent(text) / 2)), 0);
		for (auto y = -1; y <= 1; ++y)
		{
			for (auto x = -1; x <= 1; ++x)
			{
				if (x != 0 || y != 0)
				{
					g.DrawString(text, font, Theme::Border(), location + PointF(x, y));
				}
			}
		}
		g.DrawString(text, font, GetForeColor(), location);
	}
	//---------------------------------------------------------------------------
	//Event-Handling
	//---------------------------------------------------------------------------
	void TrackBar::OnMouseDown(const MouseMessage &mouse)
	{
		Control::OnMouseDown(mouse);

		drag_ = true;
		OnGotMouseCapture();
		HandleMouseEvent(mouse);
	}
	//---------------------------------------------------------------------------
	void TrackBar::OnMouseUp(const MouseMessage &mouse)
	{
		Control::OnMouseUp(mouse);

		drag_ = false;
		OnLostMouseCapture();
	}
	//---------------------------------------------------------------------------
	void TrackBar::OnMouseMove(const MouseMessage &mouse)
	{
		Control::OnMouseMove(mouse);

		if (drag_)
		{
			HandleMouseEvent(mouse);
		}
	}
	//---------------------------------------------------------------------------
	void TrackBar::HandleMouseEvent(const MouseMessage &mouse)
	{
		const auto width = std::max(1, GetWidth() - 2);
		const auto position = std::max(0, std::min(mouse.GetLocation().X - absoluteLocation_.X - 1, width));
		const auto value = static_cast<float>(position) / width * (maximum_ - minimum_);
		SetValueInternal(static_cast<int>(value / tickFrequency_ + 0.5f) * tickFrequency_);
	}
	//---------------------------------------------------------------------------
	void TrackBar::OnMouseScroll(const MouseMessage &mouse)
	{
		Control::OnMouseScroll(mouse);

		SetValueInternal(value_ + mouse.GetDelta());
	}
	//---------------------------------------------------------------------------
	bool TrackBar::OnKeyDown(const KeyboardMessage &keyboard)
	{
		if (!Control::OnKeyDown(keyboard))
		{
			switch (keyboard.GetKeyCode())
			{
				case Key::Home:
					SetValueInternal(0);
					break;;
				case Key::End:
					SetValueInternal(maximum_ - minimum_);
					break;
				case Key::Left:
				case Key::Down:
					SetValueInternal(value_ - 1);
					break;
				case Key::Right:
				case Key::Up:
					SetValueInternal(value_ + 1);
					break;
				case Key::PageDown:
					SetValueInternal(value_ - std::max(10, (maximum_ - minimum_) / 10));
					break;
				case Key::PageUp:
					SetValueInternal(value_ + std::max(10, (maximum_ - minimum_) / 10));
					break;
			}
		}

		return true;
	}
	//---------------------------------------------------------------------------
}
/*
 * OldSchoolHack GUI
 *
 * by KN4CK3R https://www.oldschoolhack.me/
 *
 * See license in OSHGui.hpp
 */

#include "TabControl.hpp"
#include "TabPage.hpp"
#include "Label.hpp"
#include "../Drawing/Theme.hpp"
#include "../Misc/TextHelper.hpp"
#include "../Misc/Exceptions.hpp"
#include <algorithm>

namespace OSHGui
{
	//---------------------------------------------------------------------------
	//static attributes
	//---------------------------------------------------------------------------
	const Drawing::SizeI TabControl::DefaultSize(200, 200);
	//---------------------------------------------------------------------------
	//Constructor
	//---------------------------------------------------------------------------
	TabControl::TabControl()
		: startIndex_(0),
		  maxIndex_(0),
		  selected_(nullptr)
	{
		type_ = ControlType::TabControl;

		lastSwitchButton_ = new TabControlSwitchButton(TabControlSwitchButton::TabControlSwitchButtonDirection::Left);
		lastSwitchButton_->GetClickEvent() += ClickEventHandler([this](Control *control)
		{
			if (startIndex_ > 0)
			{
				--startIndex_;
				CalculateButtonLocationAndCount();
			}
		});
		AddSubControl(lastSwitchButton_);

		nextSwitchButton_ = new TabControlSwitchButton(TabControlSwitchButton::TabControlSwitchButtonDirection::Right);
		nextSwitchButton_->GetClickEvent() += ClickEventHandler([this](Control *control)
		{
			if (maxIndex_ < (int)bindings_.size())
			{
				++startIndex_;
				CalculateButtonLocationAndCount();
			}
		});
		AddSubControl(nextSwitchButton_);

		SetSize(DefaultSize);
		
		ApplyStyle(Application::Instance().GetStyle());

		canRaiseEvents_ = false;
	}
	//---------------------------------------------------------------------------
	//Getter/Setter
	//---------------------------------------------------------------------------
	void TabControl::SetSize(const Drawing::SizeI &size)
	{
		Control::SetSize(size);

		CalculateButtonLocationAndCount();

		lastSwitchButton_->SetLocation(GetWidth() - TabControlSwitchButton::DefaultSize.Width, 0);
		nextSwitchButton_->SetLocation(GetWidth() - TabControlSwitchButton::DefaultSize.Width, TabControlSwitchButton::DefaultSize.Height + 1);

		if (selected_ != nullptr)
		{
			const auto tabPageSize = size.InflateEx(0, -selected_->Button->GetHeight());

			for (auto &binding : bindings_)
			{
				binding->TabPage->SetSize(tabPageSize);
			}
		}
	}
	//---------------------------------------------------------------------------
	void TabControl::SetForeColor(const Drawing::Color &color)
	{
		Control::SetForeColor(color);

		lastSwitchButton_->SetForeColor(color);
		nextSwitchButton_->SetForeColor(color);

		for (auto &binding : bindings_)
		{
			binding->Button->SetForeColor(color);
			binding->TabPage->SetForeColor(color);
		}
	}
	//---------------------------------------------------------------------------
	void TabControl::SetBackColor(const Drawing::Color &color)
	{
		Control::SetBackColor(color);

		lastSwitchButton_->SetBackColor(color);
		nextSwitchButton_->SetBackColor(color);

		for (auto &binding : bindings_)
		{
			binding->Button->SetBackColor(color);
			binding->TabPage->SetBackColor(color);
		}
	}
	//---------------------------------------------------------------------------
	TabPage* TabControl::GetTabPage(const Misc::AnsiString &text) const
	{
		for (auto &binding : bindings_)
		{
			if (binding->TabPage->GetText() == text)
			{
				return binding->TabPage;
			}
		}

		return 0;
	}
	//---------------------------------------------------------------------------
	TabPage* TabControl::GetTabPage(int index) const
	{
		if (index >= 0 && index < static_cast<int>(bindings_.size()))
		{
			return bindings_[index]->TabPage;
		}

		return nullptr;
	}
	//---------------------------------------------------------------------------
	void TabControl::SetSelectedIndex(int index)
	{
		for (auto &binding : bindings_)
		{
			if (binding->Index == index)
			{
				SelectBinding(*binding);

				return;
			}
		}
	}
	//---------------------------------------------------------------------------
	int TabControl::GetSelectedIndex() const
	{
		return selected_ != nullptr ? selected_->Index : -1;
	}
	//---------------------------------------------------------------------------
	void TabControl::SetSelectedTabPage(TabPage *tabPage)
	{
		for (auto &binding : bindings_)
		{
			if (binding->TabPage == tabPage)
			{
				SelectBinding(*binding);

				return;
			}
		}
	}
	//---------------------------------------------------------------------------
	TabPage* TabControl::GetSelectedTabPage() const
	{
		return selected_ != nullptr ? selected_->TabPage : nullptr;
	}
	//---------------------------------------------------------------------------
	bool TabControl::IsNested() const
	{
		for (auto parent = parent_; parent != nullptr; parent = parent->GetParent())
		{
			if (parent->GetType() == ControlType::TabPage || parent->GetType() == ControlType::GroupBox)
			{
				return true;
			}
		}

		return false;
	}
	//---------------------------------------------------------------------------
	SelectedIndexChangedEvent& TabControl::GetSelectedIndexChangedEvent()
	{
		return selectedIndexChangedEvent_;
	}
	//---------------------------------------------------------------------------
	//Runtime-Functions
	//---------------------------------------------------------------------------
	void TabControl::AddTabPage(TabPage *tabPage)
	{
		if (tabPage == nullptr)
		{
			#ifndef OSHGUI_DONTUSEEXCEPTIONS
			throw Misc::ArgumentNullException("tabPage");
			#endif
			return;
		}

		for (auto &binding : bindings_)
		{
			if (binding->TabPage == tabPage)
			{
				return;
			}
		}

		auto binding = std::make_unique<TabPageButtonBinding>();
		binding->Index = bindings_.size();
		binding->TabPage = tabPage;

		auto button = new TabControlButton(*binding);
		button->SetLocation(Drawing::PointI(0, 0));
		button->SetForeColor(GetForeColor());
		button->SetBackColor(GetBackColor());

		AddSubControl(button);

		tabPage->SetSize(size_.InflateEx(0, -button->GetHeight()));

		AddSubControl(tabPage);

		tabPage->button_ = button;
		binding->Button = button;

		if (bindings_.empty())
		{
			button->SetActive(true);
			tabPage->SetVisible(true);
			selected_ = binding.get();
			tabPage->SetLocation(0, button->GetSize().Height);
		}
		else
		{
			tabPage->SetVisible(false);
		}

		bindings_.push_back(std::move(binding));

		CalculateButtonLocationAndCount();
	}
	//---------------------------------------------------------------------------
	void TabControl::RemoveTabPage(TabPage *tabPage)
	{
		if (tabPage == nullptr)
		{
			#ifndef OSHGUI_DONTUSEEXCEPTIONS
			throw Misc::ArgumentNullException("tabPage");
			#endif
			return;
		}

		for (auto &binding : bindings_)
		{
			if (binding->TabPage == tabPage)
			{
				const auto wasSelected = selected_ == binding.get();

				RemoveControl(binding->Button);
				delete binding->Button;
				binding->TabPage->button_ = nullptr;
				RemoveControl(binding->TabPage);

				bindings_.erase(std::remove(std::begin(bindings_), std::end(bindings_), binding), std::end(bindings_));

				startIndex_ = 0;
				for (auto i = 0; i < static_cast<int>(bindings_.size()); ++i)
				{
					bindings_[i]->Index = i;
				}

				if (wasSelected)
				{
					selected_ = bindings_.empty() ? nullptr : bindings_.front().get();
					if (selected_ != nullptr)
					{
						selected_->Button->SetActive(true);
						selected_->TabPage->SetVisible(true);
					}
				}


				break;
			}
		}

		CalculateButtonLocationAndCount();
	}
	//---------------------------------------------------------------------------
	void TabControl::CalculateAbsoluteLocation()
	{
		Control::CalculateAbsoluteLocation();

		CalculateButtonLocationAndCount();
	}
	//---------------------------------------------------------------------------
	void TabControl::CalculateButtonLocationAndCount()
	{
		if (!bindings_.empty())
		{
			const auto count = static_cast<int>(bindings_.size());
			auto minimumWidth = 0;
			for (auto &binding : bindings_)
			{
				binding->Button->SetVisible(false);
				minimumWidth = std::max(minimumWidth, binding->Button->GetMinimumWidth());
			}

			//the buttons share their borders
			if (minimumWidth * count <= size_.Width)
			{
				startIndex_ = 0;
				maxIndex_ = count;
				for (auto i = 0; i < count; ++i)
				{
					const auto left = i * (size_.Width - 1) / count;
					bindings_[i]->Button->Arrange(left, (i + 1) * (size_.Width - 1) / count - left + 1);
				}
			}
			else
			{
				maxIndex_ = startIndex_;

				auto left = 0;
				const auto maxWidth = size_.Width - TabControlSwitchButton::DefaultSize.Width;
				while (maxIndex_ < count && left + bindings_[maxIndex_]->Button->GetMinimumWidth() <= maxWidth)
				{
					const auto button = bindings_[maxIndex_++]->Button;
					button->Arrange(left, button->GetMinimumWidth());
					left += button->GetWidth() - 1;
				}
			}

			if (selected_ != nullptr)
			{
				selected_->TabPage->SetLocation(0, selected_->Button->GetSize().Height);
			}

			if (startIndex_ != 0)
			{
				lastSwitchButton_->SetVisible(true);
			}
			else
			{
				lastSwitchButton_->SetVisible(false);
			}
			if (maxIndex_ < static_cast<int>(bindings_.size()))
			{
				nextSwitchButton_->SetVisible(true);
			}
			else
			{
				nextSwitchButton_->SetVisible(false);
			}

			Invalidate();
		}
	}
	//---------------------------------------------------------------------------
	void TabControl::SelectBinding(TabPageButtonBinding &binding)
	{
		if (selected_ != nullptr)
		{
			selected_->TabPage->SetVisible(false);
			selected_->Button->SetActive(false);
		}
		selected_ = &binding;
		selected_->Button->SetActive(true);
		selected_->TabPage->SetVisible(true);
		CalculateButtonLocationAndCount();

		selectedIndexChangedEvent_.Invoke(this);

		Invalidate();
	}
	//---------------------------------------------------------------------------
	void TabControl::ApplyStyle(const Drawing::Style &style)
	{
		Control::ApplyStyle(style);
		
		for (auto &binding : bindings_)
		{
			binding->TabPage->ApplyStyle(style);
		}
	}
	//---------------------------------------------------------------------------
	void TabControl::DrawSelf(Drawing::RenderContext &context)
	{
		Control::DrawSelf(context);

		if (selected_ != nullptr && selected_->TabPage != nullptr)
		{
			for (auto i = startIndex_; i < maxIndex_; ++i)
			{
				bindings_[i]->Button->Render();
			}

			nextSwitchButton_->Render();
			lastSwitchButton_->Render();

			selected_->TabPage->Render();
		}
	}
	//---------------------------------------------------------------------------
	//TabControl::TabControlButton
	//---------------------------------------------------------------------------
	TabControl::TabControlButton::TabControlButton(TabPageButtonBinding &binding)
		: binding_(binding),
		  label_(new Label())
	{
		active_ = false;

		label_->SetText(binding.TabPage->GetText());
		label_->SetBackColor(Drawing::Color::Empty());

		size_ = Drawing::SizeI(GetMinimumWidth(), DefaultHeight);
	}
	//---------------------------------------------------------------------------
	void TabControl::TabControlButton::SetForeColor(const Drawing::Color &color)
	{
		Control::SetForeColor(color);

		label_->SetForeColor(color);
	}
	//---------------------------------------------------------------------------
	void TabControl::TabControlButton::SetText(const Misc::AnsiString &text)
	{
		label_->SetText(text);

		if (parent_ != nullptr)
		{
			static_cast<TabControl*>(parent_)->CalculateButtonLocationAndCount();
		}
	}
	//---------------------------------------------------------------------------
	int TabControl::TabControlButton::GetMinimumWidth() const
	{
		return label_->GetWidth() + 12;
	}
	//---------------------------------------------------------------------------
	void TabControl::TabControlButton::Arrange(int left, int width)
	{
		SetSize(Drawing::SizeI(width, DefaultHeight));
		label_->SetLocation(Drawing::PointI((width - label_->GetWidth()) / 2, (DefaultHeight - label_->GetHeight()) / 2));
		SetLocation(Drawing::PointI(left, 0));
		SetVisible(true);
	}
	//---------------------------------------------------------------------------
	void TabControl::TabControlButton::SetActive(bool active)
	{
		active_ = active;

		Invalidate();
	}
	//---------------------------------------------------------------------------
	void TabControl::TabControlButton::CalculateAbsoluteLocation()
	{
		Control::CalculateAbsoluteLocation();

		label_->SetParent(this);
	}
	//---------------------------------------------------------------------------
	void TabControl::TabControlButton::OnMouseClick(const MouseMessage &mouse)
	{
		Control::OnMouseClick(mouse);

		if (!active_)
		{
			if (parent_ != nullptr)
			{
				static_cast<TabControl*>(parent_)->SetSelectedIndex(binding_.Index);
			}
		}
	}
	//---------------------------------------------------------------------------
	void TabControl::TabControlButton::DrawSelf(Drawing::RenderContext &context)
	{
		Control::DrawSelf(context);

		label_->Render();
	}
	//---------------------------------------------------------------------------
	void TabControl::TabControlButton::PopulateGeometry()
	{
		using namespace Drawing;

		Graphics g(*geometry_);

		const auto color = Theme::Get(active_ ? ThemeColor::TabActive : ThemeColor::Tab);
		g.FillRectangle(Theme::Get(ThemeColor::TabOutline), PointF(0, 0), GetSize());
		g.FillRectangleGradient(ColorRectangle(isInside_ && !active_ ? Theme::Shade(color, 1.15f) : color, Theme::Shade(color, active_ ? 0.68f : 0.51f)), PointF(1, 1), GetSize() - SizeF(2, 1));
		if (active_)
		{
			g.FillRectangle(Theme::Accent(), PointF(1, GetHeight() - 1), SizeF(GetWidth() - 2, 1));
		}
	}
	//---------------------------------------------------------------------------
	//TabControl::TabControlSwitchButton
	//---------------------------------------------------------------------------
	const Drawing::SizeI TabControl::TabControlSwitchButton::DefaultSize(9, 9);
	//---------------------------------------------------------------------------
	TabControl::TabControlSwitchButton::TabControlSwitchButton(TabControlSwitchButtonDirection direction)
		: direction_(direction)
	{
		SetSize(DefaultSize);
	}
	//---------------------------------------------------------------------------
	void TabControl::TabControlSwitchButton::PopulateGeometry()
	{
		using namespace Drawing;

		Graphics g(*geometry_);

		const auto base = Theme::Get(isInside_ ? ThemeColor::TabActive : ThemeColor::Tab);
		const auto borderColor = Theme::Get(ThemeColor::TabOutline);

		g.FillRectangle(borderColor, PointF(0, 0), GetSize());
		g.FillRectangle(base, PointF(1, 1), GetSize() - SizeF(2, 2));

		if (direction_ == TabControlSwitchButtonDirection::Left)
		{
			for (auto i = 0; i < 3; ++i)
			{
				g.FillRectangle(GetForeColor(), PointF(3 + i, 4 - i), SizeF(1, 1 + i * 2));
			}
		}
		else
		{
			for (auto i = 0; i < 3; ++i)
			{
				g.FillRectangle(GetForeColor(), PointF(3 + i, 2 + i), SizeF(1, 5 - i * 2));
			}
		}
	}
	//---------------------------------------------------------------------------
}

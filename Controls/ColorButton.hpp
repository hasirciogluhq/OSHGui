/*
 * OldSchoolHack GUI
 *
 * by KN4CK3R https://www.oldschoolhack.me/
 *
 * See license in OSHGui.hpp
 */

#ifndef OSHGUI_COLORBUTTON_HPP
#define OSHGUI_COLORBUTTON_HPP

#include "ColorPicker.hpp"

namespace OSHGui
{
	/**
	 * Small color field that opens a color picker below it.
	 */
	class OSHGUI_EXPORT ColorButton : public Control
	{
	public:
		ColorButton();

		void SetColor(const Drawing::Color &color);
		const Drawing::Color& GetColor() const;

		ColorChangedEvent& GetColorChangedEvent();

		using Control::SetSize;
		virtual void SetSize(const Drawing::SizeI &size) override;

		virtual bool GetIsFocused() const override;

	protected:
		virtual void DrawSelf(Drawing::RenderContext &context) override;
		virtual void PopulateGeometry() override;

		virtual void OnMouseClick(const MouseMessage &mouse) override;

	private:
		ColorPicker *picker_;
	};
}

#endif

/*
 * OldSchoolHack GUI
 *
 * by KN4CK3R https://www.oldschoolhack.me/
 *
 * See license in OSHGui.hpp
 */

#ifndef OSHGUI_EVENT_EVENT_HPP
#define OSHGUI_EVENT_EVENT_HPP

#include <algorithm>
#include <vector>

#include "EventHandler.hpp"
#include "../Exports.hpp"

namespace OSHGui
{
	/**
	 * Verwaltet die EventHandler eines Events.
	 */
	template<typename Signature>
	class Event
	{
	public:
		/**
		 * Registriert einen EventHandler.
		 *
		 * \param eventHandler
		 */
		Event& operator+=(const EventHandler<Signature> &eventHandler)
		{
			handlers_.push_back(eventHandler);

			return *this;
		}

		/**
		 * Entfernt einen EventHandler.
		 *
		 * \param eventHandler
		 */
		Event& operator-=(const EventHandler<Signature> &eventHandler)
		{
			handlers_.erase(std::remove(std::begin(handlers_), std::end(handlers_), eventHandler), std::end(handlers_));

			return *this;
		}

		/**
		 * Ruft alle registrierten EventHandler auf. Handler dürfen dabei hinzugefügt und entfernt werden.
		 */
		template<typename ...Params>
		void Invoke(Params&& ...params)
		{
			const auto handlers(handlers_);
			for (const auto &handler : handlers)
			{
				if (handler.GetHandler())
				{
					handler.GetHandler()(params...);
				}
			}
		}

	private:
		std::vector<EventHandler<Signature>> handlers_;
	};
}

#endif

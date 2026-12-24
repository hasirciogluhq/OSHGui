/*
 * OldSchoolHack GUI
 *
 * by KN4CK3R https://www.oldschoolhack.me/
 *
 * See license in OSHGui.hpp
 */

#ifndef OSHGUI_CURSOR_CURSORS_HPP
#define OSHGUI_CURSOR_CURSORS_HPP

#include <map>
#include <memory>
#include "Cursor.hpp"

namespace OSHGui
{
	/**
	 * Stellt eine Auflistung von Cursorn bereit.
	 */
	class OSHGUI_EXPORT Cursors
	{
	public:
		enum CursorType
		{
			/**
			 * der Standardcursor
			 */
			Default,
			/**
			 * der Textauswahlcursor
			 */
			IBeam,
			/**
			 * der Farbwahlcursor
			 */
			Pipette,
			/**
			 * der Handcursor
			 */
			Hand,
			/**
			 * der Kreiscursor
			 */
			Circle,
			/**
			 * der Wartecursor
			 */
			Wait,
			/**
			 * der Stiftcursor
			 */
			Pen
		};

		/**
		 * Ruft den angegebenen Cursor ab.
		 *
		 * \param cursorType der gewünschte Cursor
		 * \return cursor
		 */
		static const std::shared_ptr<Cursor>& Get(CursorType cursorType);
		/**
		 * Releases all cursors, because they belong to the current renderer.
		 */
		static void Clear();

	private:
		static std::map<CursorType, std::shared_ptr<Cursor> > cursors;
	};
}

#endif
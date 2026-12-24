/*
 * OldSchoolHack GUI
 *
 * by KN4CK3R https://www.oldschoolhack.me/
 *
 * See license in OSHGui.hpp
 */

#ifndef OSHGUI_EXPORTS_HPP
#define OSHGUI_EXPORTS_HPP

// The C++ classes are only available in the static library. The shared library exports the C API (Bindings/oshgui.h),
// because C++ classes can't be shared between different compilers and runtimes.
#define OSHGUI_EXPORT

#endif

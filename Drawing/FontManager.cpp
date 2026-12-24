/*
 * OldSchoolHack GUI
 *
 * by KN4CK3R https://www.oldschoolhack.me/
 *
 * See license in OSHGui.hpp
 */

#include "FontManager.hpp"
#include "../Misc/Exceptions.hpp"
#include "../Misc/HashTuple.hpp"
#include "FreeTypeFont.hpp"
#include <cstdlib>
#include <filesystem>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#undef LoadImage
#endif

namespace OSHGui
{
	namespace Drawing
	{
		namespace
		{
			namespace fs = std::filesystem;

			// "Courier New (TrueType)", "courier-new" and "CourierNew" are the same font
			std::string Normalize(std::string name)
			{
				const auto suffix = name.find(" (");
				if (suffix != std::string::npos)
				{
					name.erase(suffix);
				}

				std::string result;
				for (const auto c : name)
				{
					if (c >= 'A' && c <= 'Z')
					{
						result += static_cast<char>(c - 'A' + 'a');
					}
					else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))
					{
						result += c;
					}
				}
				return result;
			}
			//---------------------------------------------------------------------------
			std::string GetEnvironment(const char *name)
			{
				const auto value = std::getenv(name);
				return value ? value : "";
			}
			//---------------------------------------------------------------------------
#ifdef _WIN32
			std::string FindInRegistry(HKEY root, const std::string &name, const fs::path &directory)
			{
				HKEY key;
				if (RegOpenKeyExA(root, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Fonts", 0, KEY_READ, &key) != ERROR_SUCCESS)
				{
					return "";
				}

				std::string result;
				for (DWORD i = 0; result.empty(); ++i)
				{
					char valueName[512];
					char value[1024];
					DWORD valueNameLength = sizeof(valueName);
					DWORD valueLength = sizeof(value) - 1;
					DWORD type = 0;
					const auto status = RegEnumValueA(key, i, valueName, &valueNameLength, nullptr, &type, reinterpret_cast<BYTE*>(value), &valueLength);
					if (status == ERROR_MORE_DATA)
					{
						continue;
					}
					if (status != ERROR_SUCCESS)
					{
						break;
					}

					if (type == REG_SZ && Normalize(valueName) == name)
					{
						value[valueLength] = '\0';
						// an absolute path replaces the directory
						result = (directory / value).string();
					}
				}

				RegCloseKey(key);
				return result;
			}
			//---------------------------------------------------------------------------
			std::string FindFontFile(const std::string &name)
			{
				const auto directory = fs::path(GetEnvironment("WINDIR")) / "Fonts";
				auto result = FindInRegistry(HKEY_LOCAL_MACHINE, name, directory);
				return result.empty() ? FindInRegistry(HKEY_CURRENT_USER, name, directory) : result;
			}
#else
			std::string FindFontFile(const std::string &name)
			{
				const auto home = fs::path(GetEnvironment("HOME"));
				const fs::path directories[] = {
#ifdef __APPLE__
					home / "Library/Fonts",
					"/Library/Fonts",
					"/System/Library/Fonts",
#else
					home / ".local/share/fonts",
					home / ".fonts",
					"/usr/local/share/fonts",
					"/usr/share/fonts",
#endif
				};

				for (const auto &directory : directories)
				{
					std::error_code error;
					for (fs::recursive_directory_iterator it(directory, fs::directory_options::skip_permission_denied, error), end; !error && it != end; it.increment(error))
					{
						const auto extension = Normalize(it->path().extension().string());
						if ((extension == "ttf" || extension == "otf" || extension == "ttc") && Normalize(it->path().stem().string()) == name)
						{
							return it->path().string();
						}
					}
				}
				return "";
			}
#endif
		}
		//---------------------------------------------------------------------------
		std::unordered_map<std::tuple<Misc::AnsiString, float, bool>, std::weak_ptr<Drawing::Font>> FontManager::loadedFonts;
		//---------------------------------------------------------------------------
		FontPtr FontManager::LoadFont(Misc::AnsiString name, float pointSize, bool antiAliased)
		{
			const auto normalized = Normalize(name);
			if (normalized.empty())
			{
				throw Misc::ArgumentException("name");
			}

			const auto path = FindFontFile(normalized);
			if (path.empty())
			{
				throw Misc::ArgumentException("name", "font not found: " + name);
			}

			return LoadFontFromFile(path, pointSize, antiAliased);
		}
		//---------------------------------------------------------------------------
		FontPtr FontManager::LoadFontFromFile(const Misc::AnsiString &filename, float pointSize, bool antiAliased)
		{
			const auto cacheEntry = std::make_tuple(filename, pointSize, antiAliased);
			if (auto cached = loadedFonts[cacheEntry].lock())
			{
				return cached;
			}

			auto font = std::make_shared<FreeTypeFont>(filename, pointSize, antiAliased);
			loadedFonts[cacheEntry] = font;
			return font;
		}
		//---------------------------------------------------------------------------
		FontPtr FontManager::LoadBuiltInFont(float pointSize, bool antiAliased, bool bold)
		{
			static const uint8_t regularFont[] = {
				#include "DejaVuSans.ttf.h"
			};
			static const uint8_t boldFont[] = {
				#include "DejaVuSans-Bold.ttf.h"
			};

			Misc::RawDataContainer data;
			if (bold)
			{
				data.GetData().assign(std::begin(boldFont), std::end(boldFont));
			}
			else
			{
				data.GetData().assign(std::begin(regularFont), std::end(regularFont));
			}
			return LoadFontFromMemory(data, pointSize, antiAliased);
		}
		//---------------------------------------------------------------------------
		FontPtr FontManager::LoadFontFromMemory(const Misc::RawDataContainer &data, float pointSize, bool antiAliased)
		{
			return std::make_shared<FreeTypeFont>(data, pointSize, antiAliased);
		}
		//---------------------------------------------------------------------------
		void FontManager::DisplaySizeChanged(const SizeF &size)
		{
			for (auto &entry : loadedFonts)
			{
				if (const auto font = entry.second.lock())
				{
					font->DisplaySizeChanged(size);
				}
			}
		}
		//---------------------------------------------------------------------------
	}
}

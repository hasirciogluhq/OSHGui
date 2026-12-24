/*
 * OldSchoolHack GUI
 *
 * by KN4CK3R https://www.oldschoolhack.me/
 *
 * See license in OSHGui.hpp
 */

#include "ImageLoader.hpp"
#include "../Misc/Exceptions.hpp"
#include <memory>

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_NO_STDIO
#include <stb_image.h>

namespace OSHGui
{
	namespace Drawing
	{
		ImageData LoadImageFromContainerToRGBABuffer(Misc::RawDataContainer &data)
		{
			int width = 0;
			int height = 0;
			const std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(
				stbi_load_from_memory(data.GetDataPointer(), static_cast<int>(data.GetSize()), &width, &height, nullptr, 4), &stbi_image_free);
			if (!pixels)
			{
				throw Misc::Exception(stbi_failure_reason());
			}

			ImageData imageData;
			imageData.Data.assign(pixels.get(), pixels.get() + static_cast<size_t>(width) * height * 4);
			imageData.Size = SizeF(static_cast<float>(width), static_cast<float>(height));
			return imageData;
		}
		//---------------------------------------------------------------------------
		ImageData LoadImageFromFileToRGBABuffer(const Misc::AnsiString &file)
		{
			Misc::RawDataContainer data;
			data.LoadFromFile(file);
			return LoadImageFromContainerToRGBABuffer(data);
		}
		//---------------------------------------------------------------------------
	}
}

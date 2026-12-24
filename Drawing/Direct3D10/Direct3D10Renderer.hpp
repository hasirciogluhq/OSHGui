/*
 * OldSchoolHack GUI
 *
 * by KN4CK3R https://www.oldschoolhack.me/
 *
 * See license in OSHGui.hpp
 */

#ifndef OSHGUI_DRAWING_DIRECT3D10RENDERER_HPP
#define OSHGUI_DRAWING_DIRECT3D10RENDERER_HPP

#include "../BatchRenderer.hpp"
#include <d3d10_1.h>

#undef DrawText
#undef GetMessage
#undef LoadImage
#undef MessageBox

namespace OSHGui
{
	namespace Drawing
	{
		/**
		 * Draws to the bound render target. The state of the device is restored in EndRendering.
		 */
		class OSHGUI_EXPORT Direct3D10Renderer : public BatchRenderer
		{
		public:
			explicit Direct3D10Renderer(ID3D10Device *device);
			~Direct3D10Renderer() override;

			void DrawMesh(const std::vector<MeshVertex> &vertices, const std::vector<MeshBatch> &batches, const RectangleF &clip) override;
			void SetTargetArea(const RectangleF &area) override;

			using BatchRenderer::CreateTexture;
			TexturePtr CreateTexture() override;
			void BeginRendering() override;
			void EndRendering() override;
			uint32_t GetMaximumTextureSize() const override;

		private:
			struct Resources;

			std::unique_ptr<Resources> resources_;
		};
	}
}

#endif

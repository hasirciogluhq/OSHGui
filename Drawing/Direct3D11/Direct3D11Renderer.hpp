/*
 * OldSchoolHack GUI
 *
 * by KN4CK3R https://www.oldschoolhack.me/
 *
 * See license in OSHGui.hpp
 */

#ifndef OSHGUI_DRAWING_DIRECT3D11RENDERER_HPP
#define OSHGUI_DRAWING_DIRECT3D11RENDERER_HPP

#include "../BatchRenderer.hpp"
#include <d3d11.h>

#undef DrawText
#undef GetMessage
#undef LoadImage
#undef MessageBox

namespace OSHGui
{
	namespace Drawing
	{
		/**
		 * Draws to the bound render target. The state of the device context is restored in EndRendering.
		 */
		class OSHGUI_EXPORT Direct3D11Renderer : public BatchRenderer
		{
		public:
			Direct3D11Renderer(ID3D11Device *device, ID3D11DeviceContext *context);
			~Direct3D11Renderer() override;

			void DrawMesh(const std::vector<MeshVertex> &vertices, const std::vector<MeshBatch> &batches, const RectangleF &clip) override;
			void SetTargetArea(const RectangleF &area) override;

			using BatchRenderer::CreateTexture;
			TexturePtr CreateTexture() override;
			void BeginRendering() override;
			void EndRendering() override;
			uint32_t GetMaximumTextureSize() const override;

		private:
			struct Resources;
			struct SavedState;

			std::unique_ptr<Resources> resources_;
			std::unique_ptr<SavedState> saved_;
		};
	}
}

#endif

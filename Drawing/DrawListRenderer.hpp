/*
 * OldSchoolHack GUI
 *
 * by KN4CK3R https://www.oldschoolhack.me/
 *
 * See license in OSHGui.hpp
 */

#ifndef OSHGUI_DRAWING_DRAWLISTRENDERER_HPP
#define OSHGUI_DRAWING_DRAWLISTRENDERER_HPP

#include "BatchRenderer.hpp"

namespace OSHGui
{
	namespace Drawing
	{
		/**
		 * Triangles that are drawn with one texture and one clipping rectangle.
		 */
		struct DrawCommand
		{
			/** 0 means no texture */
			uint32_t TextureId;
			uint32_t FirstVertex;
			uint32_t VertexCount;
			int32_t ClipX, ClipY, ClipWidth, ClipHeight;
		};

		/**
		 * Texture change that has to be applied before the commands are drawn.
		 */
		struct TextureUpdate
		{
			uint32_t Id;
			uint32_t Width, Height;
			/** RGBA pixels, empty if the texture has to be destroyed */
			std::vector<uint8_t> Pixels;
		};

		/**
		 * Renderer without a graphics API. It collects everything into lists, that the host draws itself.
		 */
		class OSHGUI_EXPORT DrawListRenderer : public BatchRenderer
		{
		public:
			explicit DrawListRenderer(const SizeF &displaySize);

			/** The lists are valid until the next call of BeginRendering. */
			const std::vector<MeshVertex>& GetVertices() const;
			const std::vector<DrawCommand>& GetCommands() const;
			const std::vector<TextureUpdate>& GetTextureUpdates() const;

			void DrawMesh(const std::vector<MeshVertex> &vertices, const std::vector<MeshBatch> &batches, const RectangleF &clip) override;

			using BatchRenderer::CreateTexture;
			TexturePtr CreateTexture() override;
			void BeginRendering() override;
			void EndRendering() override;
			uint32_t GetMaximumTextureSize() const override;

			struct TextureState;

		private:
			std::shared_ptr<TextureState> textures_;
			std::vector<MeshVertex> vertices_;
			std::vector<DrawCommand> commands_;
			std::vector<TextureUpdate> updates_;
		};
	}
}

#endif

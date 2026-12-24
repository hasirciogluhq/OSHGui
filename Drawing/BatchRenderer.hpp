/*
 * OldSchoolHack GUI
 *
 * by KN4CK3R https://www.oldschoolhack.me/
 *
 * See license in OSHGui.hpp
 */

#ifndef OSHGUI_DRAWING_BATCHRENDERER_HPP
#define OSHGUI_DRAWING_BATCHRENDERER_HPP

#include "GeometryBuffer.hpp"
#include "Renderer.hpp"
#include "RenderTarget.hpp"
#include "Texture.hpp"
#include "TextureTarget.hpp"
#include <cstdint>
#include <memory>
#include <vector>

namespace OSHGui
{
	namespace Drawing
	{
		/**
		 * Vertex in target pixels, ready to be uploaded by a backend. Colors are straight alpha, 0..1.
		 */
		struct MeshVertex
		{
			float x, y;
			float r, g, b, a;
			float u, v;
		};

		/**
		 * Range of triangles that share the same texture and clipping state.
		 */
		struct MeshBatch
		{
			TexturePtr Texture;
			uint32_t Offset;
			uint32_t Count;
			bool Clip;
		};

		/**
		 * Backend independent part of a texture. A backend only has to implement Upload.
		 */
		class OSHGUI_EXPORT BatchTexture : public Texture
		{
		public:
			const SizeF& GetSize() const override;
			const SizeF& GetOriginalDataSize() const override;
			const std::pair<float, float>& GetTexelScaling() const override;
			void LoadFromFile(const Misc::AnsiString &path) override;
			void LoadFromMemory(const void *buffer, const SizeF &size, PixelFormat format) override;
			bool IsPixelFormatSupported(const PixelFormat format) const override;

			/**
			 * Creates a transparent texture.
			 */
			void Create(const SizeF &size);

		protected:
			/**
			 * Replaces the backend texture.
			 *
			 * \param pixels source data, never nullptr
			 * \param pitch bytes per row (or per block row)
			 * \param format never RGB, it is expanded to RGBA before
			 */
			virtual void Upload(const void *pixels, uint32_t width, uint32_t height, uint32_t pitch, PixelFormat format) = 0;

			void SetSize(const SizeF &size);

		private:
			SizeF size_;
			std::pair<float, float> texelScaling_{ 0.0f, 0.0f };
		};

		/**
		 * Base class of all renderers. It turns the geometry of the controls into triangle batches,
		 * so a backend only has to upload textures and draw meshes.
		 */
		class OSHGUI_EXPORT BatchRenderer : public Renderer
		{
		public:
			/**
			 * Draws the batches. Coordinates are relative to the current target area.
			 */
			virtual void DrawMesh(const std::vector<MeshVertex> &vertices, const std::vector<MeshBatch> &batches, const RectangleF &clip) = 0;

			/**
			 * Sets the part of the target that is drawn to.
			 */
			virtual void SetTargetArea(const RectangleF &area);
			const RectangleF& GetTargetArea() const;

			RenderTargetPtr& GetDefaultRenderTarget() override;
			GeometryBufferPtr CreateGeometryBuffer() override;
			/**
			 * \return nullptr, texture targets are not supported
			 */
			TextureTargetPtr CreateTextureTarget() override;
			TexturePtr CreateTexture() override = 0;
			TexturePtr CreateTexture(const Misc::AnsiString &path) override;
			TexturePtr CreateTexture(const SizeF &size) override;
			void SetDisplaySize(const SizeF &size) override;
			const SizeF& GetDisplaySize() const override;
			const PointF& GetDisplayDPI() const override;

		protected:
			explicit BatchRenderer(const SizeF &displaySize);

		private:
			SizeF displaySize_;
			PointF displayDPI_;
			RectangleF targetArea_;
			RenderTargetPtr defaultTarget_;
		};
	}
}

#endif

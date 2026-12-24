/*
 * OldSchoolHack GUI
 *
 * by KN4CK3R https://www.oldschoolhack.me/
 *
 * See license in OSHGui.hpp
 */

#include "DrawListRenderer.hpp"
#include <algorithm>
#include <cmath>

namespace OSHGui
{
	namespace Drawing
	{
		// Shared with the textures, because they can outlive the renderer.
		struct DrawListRenderer::TextureState
		{
			uint32_t LastId = 0;
			std::vector<TextureUpdate> Pending;

			void Destroy(uint32_t id)
			{
				const auto it = std::find_if(Pending.begin(), Pending.end(), [id](const TextureUpdate &update) { return update.Id == id; });
				if (it != Pending.end())
				{
					// the host has never seen it
					Pending.erase(it);
				}
				else
				{
					Pending.push_back({ id, 0, 0, {} });
				}
			}
		};
		//---------------------------------------------------------------------------
		namespace
		{
			class DrawListTexture : public BatchTexture
			{
			public:
				explicit DrawListTexture(std::shared_ptr<DrawListRenderer::TextureState> state)
					: state_(std::move(state))
				{

				}

				~DrawListTexture() override
				{
					if (id_ != 0)
					{
						state_->Destroy(id_);
					}
				}

				uint32_t GetId() const
				{
					return id_;
				}

			protected:
				void Upload(const void *pixels, uint32_t width, uint32_t height, uint32_t pitch, PixelFormat) override
				{
					if (id_ != 0)
					{
						state_->Destroy(id_);
					}

					const auto data = static_cast<const uint8_t*>(pixels);
					id_ = ++state_->LastId;
					state_->Pending.push_back({ id_, width, height, std::vector<uint8_t>(data, data + static_cast<size_t>(pitch) * height) });
				}

			private:
				std::shared_ptr<DrawListRenderer::TextureState> state_;
				uint32_t id_ = 0;
			};
		}
		//---------------------------------------------------------------------------
		DrawListRenderer::DrawListRenderer(const SizeF &displaySize)
			: BatchRenderer(displaySize),
			  textures_(std::make_shared<TextureState>())
		{

		}
		//---------------------------------------------------------------------------
		const std::vector<MeshVertex>& DrawListRenderer::GetVertices() const
		{
			return vertices_;
		}
		//---------------------------------------------------------------------------
		const std::vector<DrawCommand>& DrawListRenderer::GetCommands() const
		{
			return commands_;
		}
		//---------------------------------------------------------------------------
		const std::vector<TextureUpdate>& DrawListRenderer::GetTextureUpdates() const
		{
			return updates_;
		}
		//---------------------------------------------------------------------------
		TexturePtr DrawListRenderer::CreateTexture()
		{
			return std::make_shared<DrawListTexture>(textures_);
		}
		//---------------------------------------------------------------------------
		void DrawListRenderer::BeginRendering()
		{
			vertices_.clear();
			commands_.clear();
			updates_.clear();
		}
		//---------------------------------------------------------------------------
		void DrawListRenderer::EndRendering()
		{
			updates_.swap(textures_->Pending);
		}
		//---------------------------------------------------------------------------
		uint32_t DrawListRenderer::GetMaximumTextureSize() const
		{
			return 4096;
		}
		//---------------------------------------------------------------------------
		void DrawListRenderer::DrawMesh(const std::vector<MeshVertex> &vertices, const std::vector<MeshBatch> &batches, const RectangleF &clip)
		{
			const auto &area = GetTargetArea();
			const auto base = static_cast<uint32_t>(vertices_.size());

			vertices_.insert(vertices_.end(), vertices.begin(), vertices.end());
			for (auto i = base; i < vertices_.size(); ++i)
			{
				vertices_[i].x += area.GetLeft();
				vertices_[i].y += area.GetTop();
			}

			for (const auto &batch : batches)
			{
				auto left = area.GetLeft();
				auto top = area.GetTop();
				auto right = area.GetRight();
				auto bottom = area.GetBottom();
				if (batch.Clip)
				{
					left = std::max(left, clip.GetLeft());
					top = std::max(top, clip.GetTop());
					right = std::min(right, clip.GetRight());
					bottom = std::min(bottom, clip.GetBottom());
				}

				const auto x = static_cast<int32_t>(std::floor(left));
				const auto y = static_cast<int32_t>(std::floor(top));
				const auto width = static_cast<int32_t>(std::ceil(right)) - x;
				const auto height = static_cast<int32_t>(std::ceil(bottom)) - y;
				if (width <= 0 || height <= 0)
				{
					continue;
				}

				const auto id = batch.Texture ? static_cast<const DrawListTexture&>(*batch.Texture).GetId() : 0;
				if (!commands_.empty())
				{
					auto &last = commands_.back();
					if (last.TextureId == id && last.FirstVertex + last.VertexCount == base + batch.Offset
						&& last.ClipX == x && last.ClipY == y && last.ClipWidth == width && last.ClipHeight == height)
					{
						last.VertexCount += batch.Count;
						continue;
					}
				}
				commands_.push_back({ id, base + batch.Offset, batch.Count, x, y, width, height });
			}
		}
		//---------------------------------------------------------------------------
	}
}

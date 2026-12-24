/*
 * OldSchoolHack GUI
 *
 * by KN4CK3R https://www.oldschoolhack.me/
 *
 * See license in OSHGui.hpp
 */

#include "BatchRenderer.hpp"
#include "ImageLoader.hpp"
#include "RenderQueue.hpp"
#include "../Misc/Exceptions.hpp"
#include <algorithm>
#include <cmath>

namespace OSHGui
{
	namespace Drawing
	{
		namespace
		{
			class BatchGeometryBuffer : public GeometryBuffer
			{
			public:
				explicit BatchGeometryBuffer(BatchRenderer &owner)
					: owner_(owner)
				{

				}

				void SetTranslation(const Vector &translation) override
				{
					translation_ = translation;
					meshValid_ = false;
				}

				void SetRotation(const Quaternion &rotation) override
				{
					rotation_ = rotation;
					meshValid_ = false;
				}

				void SetPivot(const Vector &pivot) override
				{
					pivot_ = pivot;
					meshValid_ = false;
				}

				void SetActiveTexture(const TexturePtr &texture) override
				{
					activeTexture_ = texture;
				}

				void SetVertexDrawMode(VertexDrawMode mode) override
				{
					GeometryBuffer::SetVertexDrawMode(mode);
					lineStart_.clear();
				}

				void SetClippingActive(const bool active) override
				{
					clippingActive_ = active;
				}

				bool IsClippingActive() const override
				{
					return clippingActive_;
				}

				void SetClippingRegion(const RectangleF &region) override
				{
					const auto left = std::max(0.0f, region.GetLeft());
					const auto top = std::max(0.0f, region.GetTop());
					clip_ = RectangleF(left, top, std::max(0.0f, region.GetRight() - left), std::max(0.0f, region.GetBottom() - top));
				}

				void AppendVertex(const Vertex &vertex) override
				{
					AppendGeometry(&vertex, 1);
				}

				void AppendGeometry(const Vertex *const vertices, uint32_t count) override
				{
					for (auto i = 0u; i < count; ++i)
					{
						if (drawMode == VertexDrawMode::TriangleList)
						{
							AppendTriangleVertex(vertices[i]);
						}
						else if (lineStart_.empty())
						{
							lineStart_.push_back(vertices[i]);
						}
						else
						{
							AppendLine(lineStart_.front(), vertices[i]);
							lineStart_.clear();
						}
					}
				}

				void Draw() const override
				{
					if (vertices_.empty())
					{
						return;
					}

					if (!meshValid_ || meshTargetSize_ != owner_.GetTargetArea().GetSize())
					{
						UpdateMesh();
					}

					owner_.DrawMesh(mesh_, batches_, clip_);
				}

				void Reset() override
				{
					vertices_.clear();
					batches_.clear();
					lineStart_.clear();
					activeTexture_ = nullptr;
					meshValid_ = false;
				}

			private:
				void AppendTriangleVertex(const Vertex &vertex)
				{
					if (batches_.empty() || batches_.back().Texture != activeTexture_ || batches_.back().Clip != clippingActive_)
					{
						batches_.push_back({ activeTexture_, static_cast<uint32_t>(vertices_.size()), 0, clippingActive_ });
					}

					vertices_.push_back(vertex);
					++batches_.back().Count;
					meshValid_ = false;
				}

				// Lines are one pixel wide quads, because not every backend can draw lines.
				void AppendLine(const Vertex &from, const Vertex &to)
				{
					const auto dx = to.Position.x - from.Position.x;
					const auto dy = to.Position.y - from.Position.y;
					const auto length = std::sqrt(dx * dx + dy * dy);
					if (length <= 0.0f)
					{
						return;
					}

					const auto nx = -dy / length * 0.5f;
					const auto ny = dx / length * 0.5f;
					const auto corner = [](const Vertex &vertex, float x, float y)
					{
						auto result(vertex);
						// the pixel center is the middle of the line
						result.Position = Vector(vertex.Position.x + 0.5f + x, vertex.Position.y + 0.5f + y, vertex.Position.z);
						return result;
					};

					const Vertex quad[] = { corner(from, nx, ny), corner(to, nx, ny), corner(from, -nx, -ny), corner(to, -nx, -ny) };
					for (const auto index : { 0, 1, 2, 3, 2, 1 })
					{
						AppendTriangleVertex(quad[index]);
					}
				}

				Vector Rotate(const Vector &v) const
				{
					const auto &q = rotation_;
					const Vector t(2.0f * (q.y * v.z - q.z * v.y), 2.0f * (q.z * v.x - q.x * v.z), 2.0f * (q.x * v.y - q.y * v.x));
					return Vector(
						v.x + q.w * t.x + (q.y * t.z - q.z * t.y),
						v.y + q.w * t.y + (q.z * t.x - q.x * t.z),
						v.z + q.w * t.z + (q.x * t.y - q.y * t.x)
					);
				}

				void UpdateMesh() const
				{
					meshTargetSize_ = owner_.GetTargetArea().GetSize();

					// The camera looks at the center of the target with a field of view of 30 degrees.
					// Its distance is chosen so that everything at z = 0 maps exactly to pixels.
					const auto centerX = meshTargetSize_.Width * 0.5f;
					const auto centerY = meshTargetSize_.Height * 0.5f;
					const auto viewDistance = centerY / 0.267949192431123f;

					mesh_.clear();
					mesh_.reserve(vertices_.size());
					for (const auto &vertex : vertices_)
					{
						const auto rotated = Rotate(Vector(vertex.Position.x - pivot_.x, vertex.Position.y - pivot_.y, vertex.Position.z - pivot_.z));
						auto x = rotated.x + pivot_.x + translation_.x;
						auto y = rotated.y + pivot_.y + translation_.y;
						const auto z = rotated.z + pivot_.z + translation_.z;
						if (z != 0.0f && viewDistance > 0.0f)
						{
							const auto scale = viewDistance / std::max(viewDistance + z, viewDistance * 0.5f);
							x = centerX + (x - centerX) * scale;
							y = centerY + (y - centerY) * scale;
						}

						const auto argb = vertex.Color.GetARGB();
						const auto channel = [argb](int shift) { return static_cast<float>((argb >> shift) & 0xFF) / 255.0f; };
						mesh_.push_back({ x, y, channel(16), channel(8), channel(0), channel(24), vertex.TextureCoordinates.X, vertex.TextureCoordinates.Y });
					}

					meshValid_ = true;
				}

				BatchRenderer &owner_;

				std::vector<Vertex> vertices_;
				std::vector<Vertex> lineStart_;
				std::vector<MeshBatch> batches_;
				TexturePtr activeTexture_;

				bool clippingActive_ = true;
				RectangleF clip_{ 0.0f, 0.0f, 0.0f, 0.0f };

				Vector translation_{ 0.0f, 0.0f, 0.0f };
				Quaternion rotation_;
				Vector pivot_{ 0.0f, 0.0f, 0.0f };

				mutable std::vector<MeshVertex> mesh_;
				mutable SizeF meshTargetSize_;
				mutable bool meshValid_ = false;
			};
			//---------------------------------------------------------------------------
			class BatchRenderTarget : public RenderTarget
			{
			public:
				BatchRenderTarget(BatchRenderer &owner, const RectangleF &area)
					: owner_(owner),
					  area_(area)
				{

				}

				void Draw(const GeometryBuffer &buffer) override
				{
					buffer.Draw();
				}

				void Draw(const RenderQueue &queue) override
				{
					queue.Draw();
				}

				void SetArea(const RectangleF &area) override
				{
					area_ = area;
				}

				const RectangleF& GetArea() const override
				{
					return area_;
				}

				void Activate() override
				{
					owner_.SetTargetArea(area_);
				}

				bool IsImageryCache() const override
				{
					return false;
				}

				void Deactivate() override
				{

				}

			private:
				BatchRenderer &owner_;
				RectangleF area_;
			};
			//---------------------------------------------------------------------------
			uint32_t GetPitch(uint32_t width, Texture::PixelFormat format)
			{
				switch (format)
				{
					case Texture::PixelFormat::RGBA_DXT1:
						return ((width + 3) / 4) * 8;
					case Texture::PixelFormat::RGBA_DXT3:
					case Texture::PixelFormat::RGBA_DXT5:
						return ((width + 3) / 4) * 16;
					default:
						return width * 4;
				}
			}
		}
		//---------------------------------------------------------------------------
		//BatchTexture
		//---------------------------------------------------------------------------
		const SizeF& BatchTexture::GetSize() const
		{
			return size_;
		}
		//---------------------------------------------------------------------------
		const SizeF& BatchTexture::GetOriginalDataSize() const
		{
			return size_;
		}
		//---------------------------------------------------------------------------
		const std::pair<float, float>& BatchTexture::GetTexelScaling() const
		{
			return texelScaling_;
		}
		//---------------------------------------------------------------------------
		void BatchTexture::SetSize(const SizeF &size)
		{
			size_ = size;
			texelScaling_.first = size.Width > 0.0f ? 1.0f / size.Width : 0.0f;
			texelScaling_.second = size.Height > 0.0f ? 1.0f / size.Height : 0.0f;
		}
		//---------------------------------------------------------------------------
		bool BatchTexture::IsPixelFormatSupported(const PixelFormat format) const
		{
			return format == PixelFormat::RGB || format == PixelFormat::RGBA;
		}
		//---------------------------------------------------------------------------
		void BatchTexture::LoadFromFile(const Misc::AnsiString &path)
		{
			const auto image = LoadImageFromFileToRGBABuffer(path);
			LoadFromMemory(image.Data.data(), image.Size, PixelFormat::RGBA);
		}
		//---------------------------------------------------------------------------
		void BatchTexture::LoadFromMemory(const void *buffer, const SizeF &size, PixelFormat format)
		{
			if (!IsPixelFormatSupported(format))
			{
				throw Misc::NotSupportedException();
			}

			const auto width = static_cast<uint32_t>(size.Width);
			const auto height = static_cast<uint32_t>(size.Height);
			if (buffer == nullptr || width == 0 || height == 0)
			{
				throw Misc::ArgumentException("size");
			}

			if (format == PixelFormat::RGB)
			{
				const auto source = static_cast<const uint8_t*>(buffer);
				std::vector<uint8_t> rgba(static_cast<size_t>(width) * height * 4, 0xFF);
				for (size_t i = 0; i < static_cast<size_t>(width) * height; ++i)
				{
					std::copy_n(source + i * 3, 3, rgba.data() + i * 4);
				}
				Upload(rgba.data(), width, height, width * 4, PixelFormat::RGBA);
			}
			else
			{
				Upload(buffer, width, height, GetPitch(width, format), format);
			}

			SetSize(size);
		}
		//---------------------------------------------------------------------------
		void BatchTexture::Create(const SizeF &size)
		{
			const auto width = static_cast<uint32_t>(size.Width);
			const auto height = static_cast<uint32_t>(size.Height);
			if (width == 0 || height == 0)
			{
				throw Misc::ArgumentException("size");
			}

			const std::vector<uint8_t> pixels(static_cast<size_t>(width) * height * 4);
			Upload(pixels.data(), width, height, width * 4, PixelFormat::RGBA);

			SetSize(size);
		}
		//---------------------------------------------------------------------------
		//BatchRenderer
		//---------------------------------------------------------------------------
		BatchRenderer::BatchRenderer(const SizeF &displaySize)
			: displaySize_(displaySize),
			  displayDPI_(96.0f, 96.0f),
			  targetArea_(PointF(0.0f, 0.0f), displaySize),
			  defaultTarget_(std::make_shared<BatchRenderTarget>(*this, targetArea_))
		{

		}
		//---------------------------------------------------------------------------
		void BatchRenderer::SetTargetArea(const RectangleF &area)
		{
			targetArea_ = area;
		}
		//---------------------------------------------------------------------------
		const RectangleF& BatchRenderer::GetTargetArea() const
		{
			return targetArea_;
		}
		//---------------------------------------------------------------------------
		RenderTargetPtr& BatchRenderer::GetDefaultRenderTarget()
		{
			return defaultTarget_;
		}
		//---------------------------------------------------------------------------
		GeometryBufferPtr BatchRenderer::CreateGeometryBuffer()
		{
			return std::make_shared<BatchGeometryBuffer>(*this);
		}
		//---------------------------------------------------------------------------
		TextureTargetPtr BatchRenderer::CreateTextureTarget()
		{
			return nullptr;
		}
		//---------------------------------------------------------------------------
		TexturePtr BatchRenderer::CreateTexture(const Misc::AnsiString &path)
		{
			auto texture = CreateTexture();
			texture->LoadFromFile(path);
			return texture;
		}
		//---------------------------------------------------------------------------
		TexturePtr BatchRenderer::CreateTexture(const SizeF &size)
		{
			auto texture = CreateTexture();
			std::static_pointer_cast<BatchTexture>(texture)->Create(size);
			return texture;
		}
		//---------------------------------------------------------------------------
		void BatchRenderer::SetDisplaySize(const SizeF &size)
		{
			if (size != displaySize_)
			{
				displaySize_ = size;

				auto area = defaultTarget_->GetArea();
				area.SetSize(size);
				defaultTarget_->SetArea(area);
			}
		}
		//---------------------------------------------------------------------------
		const SizeF& BatchRenderer::GetDisplaySize() const
		{
			return displaySize_;
		}
		//---------------------------------------------------------------------------
		const PointF& BatchRenderer::GetDisplayDPI() const
		{
			return displayDPI_;
		}
		//---------------------------------------------------------------------------
	}
}

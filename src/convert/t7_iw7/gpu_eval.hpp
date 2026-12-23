#pragma once

#include "assets/material_texture.hpp"

#include <d3d11.h>
#include <wrl/client.h>

namespace zonetool::t7
{
	namespace converter::iw7::gpu_eval
	{
		enum class input_kind : std::uint8_t
		{
			position,
			system,
			uv,
			constant,
		};

		struct input_element
		{
			std::string semantic;
			std::uint32_t semantic_index = 0;
			std::uint32_t system_value = 0;
			std::uint32_t component_type = 0;
			std::uint32_t reg = 0;
			std::uint32_t mask = 0;
			std::uint32_t interpolation = 0;
			input_kind kind = input_kind::constant;
			float value[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
		};

		struct texture
		{
			std::uint32_t slot = 0;
			const GfxImage* image = nullptr;
			bool constant = false;
			float value[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			std::uint32_t width = 1;
			std::uint32_t height = 1;
		};

		struct sampler
		{
			std::uint32_t slot = 0;
			material_texture::address_mode u = material_texture::address_mode::wrap;
			material_texture::address_mode v = material_texture::address_mode::wrap;
		};

		struct program
		{
			const std::uint8_t* bytecode = nullptr;
			std::size_t bytecode_size = 0;
			std::vector<input_element> inputs;
			std::vector<std::pair<std::uint32_t, const std::vector<std::uint8_t>*>> cbuffers;
			std::vector<texture> textures;
			std::vector<sampler> samplers;
			std::optional<std::uint32_t> pixel_constant_slot;
			float pixel_constant[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
		};

		struct level
		{
			std::uint32_t width;
			std::uint32_t height;
			float origin_u;
			float origin_v;
			float span_u;
			float span_v;
		};

		struct region
		{
			std::uint32_t x;
			std::uint32_t y;
			std::uint32_t width;
			std::uint32_t height;
		};

		std::array<std::uint32_t, 4> container_checksum(const std::uint8_t* data, std::size_t size);

		struct pack_options
		{
			bool raw = false;
			bool decal = false;
			bool writes_normal = true;
			bool writes_gloss = true;
			bool writes_specular = true;
			bool writes_occlusion = true;
			bool occlusion = false;
			bool coloured_specular = false;
			float underlying_gloss = 0.0f;
		};

		class context
		{
		public:
			static constexpr std::uint32_t max_tile = 1024;

			static std::unique_ptr<context> create();

			~context();

			ID3D11Device* device() const { return this->device_.Get(); }

			void trim();

			bool bind(const program& p, std::string& why, bool& shader_failed);

			void run(const level& l, const region& r, std::uint32_t parity_shift, std::uint32_t target_mask,
				std::vector<float> (&out)[3]);

			void draw(const level& l, const region& r, bool other_parity);

			std::vector<float> read_target(std::uint32_t target, const region& r);

			bool can_pack();

			void begin_level(std::uint32_t width, std::uint32_t height, bool covered);

			void pack(const region& r, const pack_options& o);

			std::vector<std::uint8_t> read_packed(std::uint32_t which, const region& r);

			std::vector<std::uint8_t> read_covered();

			std::vector<std::uint8_t> compress_packed(std::uint32_t which);

			bool take_backlit();

			std::vector<std::vector<std::uint8_t>> compress_bc7(std::uint32_t width, std::uint32_t height,
				const std::vector<std::vector<std::uint8_t>>& levels);

		private:
			void ensure_bc7_pipeline(std::size_t work_blocks, std::size_t readback_blocks);
			void bc7_encode_to_readback(std::uint32_t w, std::uint32_t h, ID3D11ShaderResourceView* source, std::uint32_t dst_block_offset);
			std::vector<std::uint8_t> bc7_blocks(std::uint32_t w, std::uint32_t h, ID3D11ShaderResourceView* source);
			context() = default;

			ID3D11ShaderResourceView* image_view(const GfxImage* image);
			ID3D11ShaderResourceView* constant_view(const float value[4], std::uint32_t width, std::uint32_t height);
			ID3D11SamplerState* sampler_state(material_texture::address_mode u, material_texture::address_mode v);

			void set_tile_constants(const level& l, const region& r);
			void draw_pass(std::uint32_t parity_shift, const region& r, ID3D11RenderTargetView* const (&views)[3]);
			std::vector<std::uint8_t> read_texture(ID3D11Texture2D* texture, DXGI_FORMAT format, std::uint32_t texel_size, const region& r);

			Microsoft::WRL::ComPtr<ID3D11Device> device_;
			Microsoft::WRL::ComPtr<ID3D11DeviceContext> context_;
			Microsoft::WRL::ComPtr<ID3D11Texture2D> targets_[4];
			Microsoft::WRL::ComPtr<ID3D11RenderTargetView> target_views_[4];
			Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> target_srvs_[4];
			Microsoft::WRL::ComPtr<ID3D11Texture2D> staging_[3];

			int pack_state_ = 0; // 0 not made yet, 1 made, -1 failed
			Microsoft::WRL::ComPtr<ID3D11ComputeShader> pack_shader_;
			Microsoft::WRL::ComPtr<ID3D11Buffer> pack_constants_;
			Microsoft::WRL::ComPtr<ID3D11Buffer> flags_;
			Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> flags_uav_;
			Microsoft::WRL::ComPtr<ID3D11Buffer> flags_readback_;
			std::uint32_t level_width_ = 0;
			std::uint32_t level_height_ = 0;
			Microsoft::WRL::ComPtr<ID3D11Texture2D> packed_[2];
			Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> packed_uavs_[2];
			Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> packed_views_[2];
			Microsoft::WRL::ComPtr<ID3D11Texture2D> covered_;
			Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> covered_uav_;
			Microsoft::WRL::ComPtr<ID3D11Buffer> tile_constants_;
			Microsoft::WRL::ComPtr<ID3D11RasterizerState> rasterizer_;
			Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depth_;

			std::unordered_map<const void*, Microsoft::WRL::ComPtr<ID3D11PixelShader>> pixel_shaders_;
			std::unordered_map<std::string, Microsoft::WRL::ComPtr<ID3D11VertexShader>> vertex_shaders_;
			std::unordered_map<const GfxImage*, Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>> images_;
			std::size_t image_bytes_ = 0;
			std::map<std::vector<float>, Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>> constants_;
			std::map<std::pair<int, int>, Microsoft::WRL::ComPtr<ID3D11SamplerState>> samplers_;

			Microsoft::WRL::ComPtr<ID3D11ComputeShader> bc7_mode456_;
			Microsoft::WRL::ComPtr<ID3D11ComputeShader> bc7_mode137_;
			Microsoft::WRL::ComPtr<ID3D11ComputeShader> bc7_encode_;
			Microsoft::WRL::ComPtr<ID3D11Buffer> bc7_constants_;
			Microsoft::WRL::ComPtr<ID3D11Buffer> bc7_buffers_[3];
			Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> bc7_views_[3];
			Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> bc7_uavs_[3];
			Microsoft::WRL::ComPtr<ID3D11Buffer> bc7_readback_;
			Microsoft::WRL::ComPtr<ID3D11Query> bc7_fence_;
			std::size_t bc7_capacity_ = 0;
			std::size_t bc7_readback_capacity_ = 0;
			int bc7_checked_ = 0; // 0 not yet, 1 ok, -1 DirectXTex is used

			ID3D11PixelShader* pixel_shader_ = nullptr;
			ID3D11VertexShader* vertex_shader_ = nullptr;
			std::vector<Microsoft::WRL::ComPtr<ID3D11Buffer>> cbuffers_;
			std::vector<ID3D11Buffer*> cbuffer_slots_;
			std::vector<ID3D11ShaderResourceView*> view_slots_;
			std::vector<ID3D11SamplerState*> sampler_slots_;
		};
	}
}

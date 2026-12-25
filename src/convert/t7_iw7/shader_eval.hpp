#pragma once

#include <bitset>

namespace zonetool::t7
{
	namespace converter::iw7::shader_eval
	{
		constexpr std::uint32_t lane_count = 64;
		using lane_mask = std::uint64_t;
		constexpr lane_mask all_lanes = ~lane_mask(0);

		struct cbuffer_variable
		{
			std::string name;
			std::uint32_t offset;
			std::uint32_t size;
		};

		struct cbuffer_desc
		{
			std::string name;
			std::uint32_t size;
			std::vector<cbuffer_variable> variables;
		};

		struct binding_desc
		{
			std::string name;
			std::uint32_t input_type;
			std::uint32_t dimension;
			std::uint32_t bind_point;
			std::uint32_t bind_count;
		};

		struct signature_desc
		{
			std::string semantic;
			std::uint32_t semantic_index;
			std::uint32_t system_value;
			std::uint32_t component_type;
			std::uint32_t reg;
			std::uint32_t mask;
			std::uint32_t interpolation = 0;
		};

		enum class operand_kind : std::uint8_t
		{
			null,
			temp,
			indexable_temp,
			input,
			output,
			immediate,
			cbuffer,
			icb,
			resource,
			sampler,
			other,
		};

		struct operand
		{
			operand_kind kind = operand_kind::null;
			std::uint8_t component_count = 0;
			std::uint8_t mask = 0;
			std::uint8_t swizzle[4] = { 0, 1, 2, 3 };
			std::uint8_t modifier = 0; // 1 neg, 2 abs, 3 -abs
			std::uint32_t index[2] = { 0, 0 };
			bool relative = false;
			operand_kind relative_kind = operand_kind::null;
			std::uint32_t relative_register = 0;
			std::uint8_t relative_component = 0;
			std::uint32_t immediate[4] = { 0, 0, 0, 0 };
		};

		struct instruction
		{
			std::uint16_t opcode = 0;
			bool saturate = false;
			bool test_nonzero = false;
			std::int8_t offsets[3] = { 0, 0, 0 };
			std::vector<operand> operands;
		};

		class program
		{
		public:
			static std::shared_ptr<program> parse(const std::uint8_t* data, std::size_t size);

			const std::vector<cbuffer_desc>& cbuffers() const { return this->cbuffers_; }
			const std::vector<binding_desc>& bindings() const { return this->bindings_; }
			const std::vector<signature_desc>& inputs() const { return this->inputs_; }
			const std::vector<signature_desc>& outputs() const { return this->outputs_; }
			const std::vector<instruction>& instructions() const { return this->instructions_; }

			const binding_desc* find_binding(const std::string& name, std::uint32_t input_type) const;
			const cbuffer_desc* find_cbuffer(const std::string& name) const;
			const signature_desc* find_input(const std::string& semantic, std::uint32_t semantic_index) const;

			std::uint32_t temp_count() const { return this->temp_count_; }
			const std::vector<std::pair<std::uint32_t, std::uint32_t>>& indexable_temps() const { return this->indexable_temps_; }
			const std::vector<std::uint32_t>& immediate_cbuffer() const { return this->icb_; }

			std::string describe(std::size_t instruction_index) const;

		private:
			std::vector<cbuffer_desc> cbuffers_;
			std::vector<binding_desc> bindings_;
			std::vector<signature_desc> inputs_;
			std::vector<signature_desc> outputs_;
			std::vector<instruction> instructions_;
			std::vector<std::string> text_;
			std::uint32_t temp_count_ = 0;
			std::vector<std::pair<std::uint32_t, std::uint32_t>> indexable_temps_;
			std::vector<std::uint32_t> icb_;
		};

		class texture_source
		{
		public:
			virtual ~texture_source() = default;
			virtual void dimensions(std::uint32_t mip, std::uint32_t& width, std::uint32_t& height, std::uint32_t& levels) const = 0;
			virtual void sample(float u, float v, float lod, std::int32_t offset_u, std::int32_t offset_v, float out[4]) const = 0;
			virtual void load(std::int32_t x, std::int32_t y, std::int32_t mip, float out[4]) const = 0;
		};

		struct sample_probe
		{
			std::uint32_t texture_slot;
			float dudx;
			float dvdx;
			float dudy;
			float dvdy;
			float u;
			float v;
			std::int32_t offset_u;
			std::int32_t offset_v;
		};

		class machine
		{
		public:
			explicit machine(std::shared_ptr<program> prog);

			void enable_probe(bool enabled) { this->probing_ = enabled; this->probes_.clear(); }
			const std::vector<sample_probe>& probes() const { return this->probes_; }

			void set_unbound_resources_zero(bool enabled) { this->unbound_zero_ = enabled; }

			void bind_cbuffer(std::uint32_t slot, const void* data, std::size_t size);
			void bind_texture(std::uint32_t slot, const texture_source* source);
			void bind_structured(std::uint32_t slot, const void* data, std::size_t size, std::uint32_t stride);

			void set_input(std::uint32_t reg, std::uint32_t component, std::uint32_t lane, std::uint32_t bits);
			void set_input(std::uint32_t reg, std::uint32_t component, std::uint32_t lane, float value);

			void run();

			float output(std::uint32_t reg, std::uint32_t component, std::uint32_t lane) const;
			std::uint32_t output_bits(std::uint32_t reg, std::uint32_t component, std::uint32_t lane) const;
			lane_mask discarded() const { return this->discarded_; }

		private:
			using lanes = std::array<std::uint32_t, lane_count>;
			using reg4 = std::array<lanes, 4>;

			void fetch(const operand& op, reg4& out, bool integer) const;
			void store(const operand& op, const reg4& value, bool saturate);
			std::uint32_t read_index(const operand& op, std::uint32_t lane) const;
			void sample(const instruction& ins, std::size_t index);
			void fail(std::size_t index, const char* why) const;

			std::shared_ptr<program> program_;
			std::vector<reg4> temps_;
			std::vector<std::vector<reg4>> indexable_;
			std::vector<reg4> inputs_;
			std::vector<reg4> outputs_;
			std::vector<std::vector<std::uint32_t>> cbuffers_;
			std::vector<const texture_source*> textures_;
			struct structured_buffer
			{
				std::vector<std::uint8_t> data;
				std::uint32_t stride = 0;
			};
			std::unordered_map<std::uint32_t, structured_buffer> buffers_;
			lane_mask active_ = all_lanes;
			lane_mask discarded_ = 0;
			bool probing_ = false;
			bool unbound_zero_ = false;
			std::vector<sample_probe> probes_;
		};

		struct taint_result
		{
			using texture_set = std::bitset<512>;
			using input_set = std::bitset<128>;

			std::vector<std::array<texture_set, 4>> output_textures;
			std::vector<std::array<input_set, 4>> output_inputs;
			texture_set discard_textures;
			input_set discard_inputs;
		};

		taint_result analyse(const program& prog);

		struct colour_source
		{
			enum class kind : std::uint8_t
			{
				unknown,
				one,
				channel,
				linearised,
			};

			kind what = kind::unknown;
			std::uint8_t channel = 0;
		};

		std::array<std::vector<colour_source>, 2> vertex_colour(const program& vs);

		std::optional<std::array<float, 4>> constant_output(const std::shared_ptr<program>& vs, const signature_desc& output,
			std::uint32_t slot, const std::vector<std::uint8_t>& constants);
	}
}

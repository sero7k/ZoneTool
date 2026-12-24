#include <std_include.hpp>
#include "shader_constants.hpp"

namespace zonetool::t8::converter::t9::shader_constants
{
	namespace
	{
		using dxbc::value;
		using dxbc::value_kind;

		constexpr auto material_buffer = 0u;
		constexpr auto dielectric_specular = 0.04f;
		constexpr auto color_slot = 0xA0AB1041;
		constexpr auto sky_cloud_slot = 0x404EF853; // only sky shaders have it

		struct slot_names
		{
			std::uint32_t slot;
			const char* tint;
			const char* range;
			const char* height;
			const char* scale;
		};

		constexpr std::array<slot_names, 16> known_slots
		{{
			{0xA0AB1041, "colorTint", nullptr, nullptr, "colorMapScale"},
			{0x80951342, "colorTint2", nullptr, nullptr, "colorMapScale2"},
			{0x80951343, "colorTint3", nullptr, nullptr, "colorMapScale3"},
			{0xEC443804, "specColorTint", nullptr, nullptr, "specColorMapScale"},
			{0x4ED66430, "specColorTint2", nullptr, nullptr, "specColorMapScale2"},
			{0x4ED66431, "specColorTint3", nullptr, nullptr, "specColorMapScale3"},
			{0x6D0A6C98, nullptr, "glossRange", nullptr, "glossMapScale"},
			{0x56B697BB, nullptr, "glossRange2", nullptr, "glossMapScale2"},
			{0x59D30D0F, nullptr, nullptr, "baseNormalHeight", "normalMapScale"},
			{0xEB529B4D, nullptr, nullptr, "detailScaleHeight", "detailScale"},
			{0x55A604DC, nullptr, nullptr, "detailScaleHeight1", "detailScale1"},
			{0x55A604DF, nullptr, nullptr, "detailScaleHeight2", "detailScale2"},
			{0x55A604DE, nullptr, nullptr, "detailScaleHeight3", "detailScale3"},
			{0x04429A80, nullptr, nullptr, nullptr, "mixScale"},
			{0x34D849D5, nullptr, nullptr, nullptr, "revealScale"},
			{0x34614347, "emissiveTint", nullptr, nullptr, "emissiveMapScale"},
		}};

		class finder
		{
		public:
			explicit finder(const MaterialDrawMethod& method)
				: shader_(method.shaderSet->programs[1]->bytecode, method.shaderSet->programs[1]->bytecodeSize, material_buffer)
			{
				const auto pixel_texture = 0x101u;
				const auto pixel_code_texture = 0x401u;
				const auto resolved_scene = 0xEu;
				for (auto i = 0; method.args && i < method.argCounts[0] + method.argCounts[1]; i++)
				{
					if ((method.args[i].type & 0xFFFF) == pixel_texture)
					{
						this->slots_[method.args[i].type >> 16 & 0xFF] = method.args[i].value;
					}
					else if ((method.args[i].type & 0xFFFF) == pixel_code_texture && method.args[i].value == resolved_scene)
					{
						this->scene_ = method.args[i].type >> 16 & 0xFF;
					}
				}
			}

			layout find()
			{
				for (const auto& entry : this->shader_.values)
				{
					switch (entry.kind)
					{
					case value_kind::multiply:
						this->find_tint(entry);
						this->find_height(entry);
						this->find_flat_gloss(entry);
						this->find_sky_scale(entry);
						break;
					case value_kind::add:
						this->find_range(entry);
						break;
					case value_kind::sample:
						this->find_scale(entry);
						this->find_distortion(entry);
						break;
					default:
						break;
					}
				}

				auto gloss = this->flat_gloss_.begin();
				for (const auto* name : {"glossRange", "glossRange2"})
				{
					if (!this->found_.contains(name) && gloss != this->flat_gloss_.end())
					{
						this->found_[name] = {*gloss, *gloss};
						++gloss;
					}
				}

				layout result;
				result.color_mask = this->shader_.color_mask;
				result.has_color_specular = this->has_color_specular_;
				for (const auto& [name, offsets] : this->found_)
				{
					if (std::ranges::all_of(offsets, [](const auto& offset) { return offset.has_value(); }))
					{
						auto& field = result.fields.emplace_back(name);
						std::ranges::transform(offsets, std::back_inserter(field.offsets), [](const auto& offset) { return *offset; });
					}
				}

				return result;
			}

		private:
			dxbc::pixel_shader shader_;
			std::map<std::uint32_t, std::uint32_t> slots_; // texture register to the hash of its name
			std::map<std::string, std::vector<std::optional<std::uint32_t>>> found_;
			std::set<std::uint32_t> flat_gloss_;
			std::optional<std::uint32_t> scene_; // texture register
			bool has_color_specular_ = false;

			const value& get(const std::uint32_t index) const
			{
				return this->shader_.values[index];
			}

			bool is_color(const std::uint32_t index) const
			{
				const auto& entry = this->get(index);
				return entry.kind == value_kind::sample && this->slots_.contains(entry.index) && this->slots_.at(entry.index) == color_slot;
			}

			const slot_names* find_slot(const std::uint32_t index) const
			{
				const auto& entry = this->get(index);
				if (entry.kind != value_kind::sample || !this->slots_.contains(entry.index))
				{
					return nullptr;
				}

				const auto found = std::ranges::find(known_slots, this->slots_.at(entry.index), &slot_names::slot);
				return found != known_slots.end() ? &*found : nullptr;
			}

			void set(const char* name, const std::size_t count, const std::size_t component, const std::uint32_t offset)
			{
				if (name && component < count)
				{
					auto& offsets = this->found_[name];
					offsets.resize(count);
					if (!offsets[component])
					{
						offsets[component] = offset;
					}
				}
			}

			const value* find_operand(const value& entry, const value_kind kind) const
			{
				for (const auto operand : entry.operands)
				{
					if (this->get(operand).kind == kind)
					{
						return &this->get(operand);
					}
				}

				return nullptr;
			}

			bool has_literal(const value& entry, const float number) const
			{
				const auto* literal = this->find_operand(entry, value_kind::literal);
				return literal && std::abs(literal->number - number) < 1e-4f;
			}

			std::optional<std::uint32_t> find_offset_constant(const value& product, const float base) const // the constant of x * (constant - base)
			{
				for (const auto operand : product.operands)
				{
					const auto& difference = this->get(operand);
					const auto* constant = difference.kind == value_kind::add ? this->find_operand(difference, value_kind::constant) : nullptr;
					if (constant && this->has_literal(difference, -base))
					{
						return constant->index;
					}
				}

				return {};
			}

			void find_height(const value& entry)
			{
				const auto* constant = this->find_operand(entry, value_kind::constant);
				for (const auto operand : constant ? entry.operands : std::vector<std::uint32_t>{})
				{
					for (const auto part : this->shader_.flatten(operand, value_kind::add))
					{
						if (const auto* slot = this->find_slot(part))
						{
							this->set(slot->height, 1, 0, constant->index);
						}
					}
				}
			}

			void find_flat_gloss(const value& entry) // without a map, over the 17 steps of the gloss
			{
				const auto* constant = this->find_operand(entry, value_kind::constant);
				if (constant && this->has_literal(entry, 1.0f / 17.0f))
				{
					this->flat_gloss_.emplace(constant->index);
				}
			}

			void find_sky_scale(const value& entry) // the last factor of the picture with its clouds
			{
				if (std::ranges::none_of(this->slots_, [](const auto& slot) { return slot.second == sky_cloud_slot; }))
				{
					return;
				}

				const auto* constant = this->find_operand(entry, value_kind::constant);
				if (constant && !constant->negative && std::ranges::any_of(this->shader_.find_all(static_cast<std::uint32_t>(&entry - this->shader_.values.data())), [this](const std::uint32_t child) { return this->is_color(child); }))
				{
					this->found_["skyScale"] = {constant->index};
				}
			}

			void find_tint(const value& entry)
			{
				std::vector<std::uint32_t> factors;
				for (const auto operand : entry.operands)
				{
					const auto parts = this->shader_.flatten(operand, value_kind::multiply);
					factors.insert(factors.end(), parts.begin(), parts.end());
				}

				const slot_names* slot = nullptr;
				auto component = 0u;
				for (const auto factor : factors)
				{
					if (const auto* found = this->find_slot(factor); found && found->tint)
					{
						slot = found;
						component = this->get(factor).component;
					}
				}

				if (!slot)
				{
					return;
				}

				for (const auto factor : factors)
				{
					const auto& part = this->get(factor);
					if (part.kind == value_kind::constant && !part.negative)
					{
						this->set(slot->tint, 3, component, part.index);
					}
					else if (part.kind == value_kind::add && this->has_literal(part, 1.0f)) // white outside the mask
					{
						const auto* masked = this->find_operand(part, value_kind::multiply);
						if (const auto constant = masked ? this->find_offset_constant(*masked, 1.0f) : std::nullopt)
						{
							this->set(slot->tint, 3, component, *constant);
						}
					}
				}
			}

			void find_range(const value& entry)
			{
				const auto* product = this->find_operand(entry, value_kind::multiply);
				if (!product)
				{
					return;
				}

				const slot_names* slot = nullptr;
				for (const auto operand : product->operands)
				{
					for (const auto part : this->shader_.flatten(operand, value_kind::add))
					{
						slot = slot ? slot : this->find_slot(part);
					}
				}

				if (this->has_literal(entry, dielectric_specular))
				{
					if (const auto constant = this->find_offset_constant(*product, dielectric_specular))
					{
						const auto* name = slot ? slot->tint : "specColorTint";
						const auto offset = *constant;
						if (name && (std::string_view(name).starts_with("specColorTint")))
						{
							auto& offsets = this->found_[name];
							offsets.resize(3);
							offsets[0] = std::min(offsets[0].value_or(offset), offset);
							offsets[1] = *offsets[0] + 4;
							offsets[2] = *offsets[0] + 8;
						}
					}
				}

				const auto* low = this->find_operand(entry, value_kind::constant);
				if (slot && slot->range && low)
				{
					for (const auto operand : product->operands)
					{
						const auto& width = this->get(operand);
						for (const auto part : width.kind == value_kind::add ? width.operands : std::vector<std::uint32_t>{})
						{
							if (const auto& high = this->get(part); high.kind == value_kind::constant && !high.negative && high.index != low->index)
							{
								this->set(slot->range, 2, 0, low->index);
								this->set(slot->range, 2, 1, high.index);
							}
						}
					}
				}
			}

			void find_distortion(const value& entry) // PS of techset 6aae01c8ade153ce
			{
				if (entry.index != this->scene_)
				{
					return;
				}

				for (const auto operand : entry.operands)
				{
					for (const auto index : this->shader_.find_all(operand))
					{
						const auto& part = this->get(index);
						const auto* constant = part.kind == value_kind::multiply ? this->find_operand(part, value_kind::constant) : nullptr;
						const auto children = constant ? this->shader_.find_all(index) : std::vector<std::uint32_t>{};
						const auto color = std::ranges::find_if(children, [this](const std::uint32_t child) { return this->is_color(child); });
						if (color != children.end())
						{
							this->set("distortionScale", 2, this->get(*color).component, constant->index);
						}
					}
				}
			}

			void find_scale(const value& entry)
			{
				if (!this->slots_.contains(entry.index))
				{
					return;
				}

				const auto hash = this->slots_.at(entry.index);
				if (hash == 0xEC443804 && entry.component > 0 && entry.component < 3)
				{
					this->has_color_specular_ = true;
				}

				const auto found = std::ranges::find(known_slots, hash, &slot_names::slot);
				for (auto axis = 0u; found != known_slots.end() && axis < entry.operands.size(); axis++)
				{
					for (const auto index : this->shader_.find_all(entry.operands[axis]))
					{
						const auto& part = this->get(index);
						const auto* constant = part.kind == value_kind::multiply ? this->find_operand(part, value_kind::constant) : nullptr;
						if (constant && std::ranges::any_of(this->shader_.find_all(index), [this](const std::uint32_t child) { return this->get(child).kind == value_kind::input; }))
						{
							this->set(found->scale, 2, axis, constant->index);
							break;
						}
					}
				}
			}
		};
	}

	layout read(const MaterialDrawMethod& method)
	{
		const auto* program = method.shaderSet ? method.shaderSet->programs[1] : nullptr;
		return program && program->bytecode ? finder(method).find() : layout{};
	}
}

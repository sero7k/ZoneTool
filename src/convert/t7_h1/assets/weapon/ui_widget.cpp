#include <std_include.hpp>
#include "ui_widget.hpp"

#include <t7_iw7/assets/material_texture.hpp>
#include <utils/string.hpp>

#include <DirectXMath.h>

namespace zonetool::t7::converter::h1::ui_widget
{
	namespace
	{
		namespace source = zonetool::t7::converter::iw7;

		constexpr auto picture_size = 1024u;

		enum class opcode : std::uint32_t // HavokScript of BO3
		{
			get_field = 0,
			call_i = 2,
			call_c = 3,
			get_global = 6,
			move = 7,
			self = 8,
			load_bool = 13,
			set_field = 15,
			load_k = 25,
			load_nil = 26,
			call_m = 29,
			call = 30,
			get_up_value = 38,
			new_table = 52,
			closure = 66,
			get_field_r1 = 73,
			set_field_r1 = 74,
			call_i_r1 = 77,
			get_field_slot = 81,
		};

		struct axis
		{
			bool from_low = true;
			bool from_high = true;
			float low = 0.0f;
			float high = 0.0f;
		};

		struct element
		{
			axis x;
			axis y;
			std::array<float, 3> color{1.0f, 1.0f, 1.0f};
			float alpha = 1.0f;
			float scale = 1.0f;
			std::array<float, 3> rotation{};
			std::string image;
			bool adds = false;
			bool is_window = false;
			std::vector<std::shared_ptr<element>> children;
			std::unordered_map<std::string, std::shared_ptr<element>> fields;
		};

		struct value
		{
			enum class kind
			{
				none,
				number,
				text,
				global,
				method,
				object,
			};

			kind type = kind::none;
			float number = 0.0f;
			std::string text;
			std::shared_ptr<element> object;
		};

		struct function
		{
			std::vector<std::uint32_t> code;
			std::vector<value> constants;
			std::vector<function> children;
		};

		class reader
		{
		public:
			explicit reader(const std::string_view data)
				: data_(data)
			{
			}

			template <typename T>
			T read()
			{
				if (this->position_ + sizeof(T) > this->data_.size())
				{
					throw std::runtime_error("the script ends too early");
				}

				T result{};
				std::memcpy(&result, this->data_.data() + this->position_, sizeof(T));
				this->position_ += sizeof(T);
				return result;
			}

			std::string read_text(const std::size_t size)
			{
				if (size > this->data_.size() - this->position_)
				{
					throw std::runtime_error("the script has a text that is too long");
				}

				const auto result = this->data_.substr(this->position_, size);
				this->position_ += size;
				return std::string(result.substr(0, result.find('\0')));
			}

			void align()
			{
				this->position_ = (this->position_ + 3) & ~std::size_t{3};
			}

			std::size_t left() const
			{
				return this->data_.size() - std::min(this->position_, this->data_.size());
			}

		private:
			std::string_view data_;
			std::size_t position_ = 0;
		};

		value read_constant(reader& script)
		{
			switch (const auto type = script.read<std::uint8_t>())
			{
			case 0:
				return {};
			case 1:
				return {.type = value::kind::number, .number = static_cast<float>(script.read<std::uint8_t>())};
			case 2:
			case 11:
				script.read<std::uint64_t>();
				return {};
			case 3:
				return {.type = value::kind::number, .number = script.read<float>()};
			case 4:
				return {.type = value::kind::text, .text = script.read_text(script.read<std::uint64_t>())};
			default:
				throw std::runtime_error(std::format("the script has a constant of type {}", type));
			}
		}

		function read_function(reader& script)
		{
			function result;
			script.read<std::uint32_t>(); // upvalues
			script.read<std::uint32_t>(); // parameters
			script.read<std::uint8_t>(); // flags
			script.read<std::uint32_t>(); // registers
			const auto code_count = script.read<std::uint64_t>();
			script.align();
			if (code_count > script.left() / sizeof(std::uint32_t))
			{
				throw std::runtime_error("the script has too much code");
			}

			for (auto i = 0ull; i < code_count; i++)
			{
				result.code.emplace_back(script.read<std::uint32_t>());
			}

			const auto constant_count = script.read<std::uint32_t>();
			for (auto i = 0u; i < constant_count; i++)
			{
				result.constants.emplace_back(read_constant(script));
			}

			if (script.read<std::uint32_t>())
			{
				script.read<std::uint32_t>(); // hash
			}

			const auto child_count = script.read<std::uint32_t>();
			for (auto i = 0u; i < child_count; i++)
			{
				result.children.emplace_back(read_function(script));
			}

			return result;
		}

		function read_script(const RawFile* file)
		{
			reader script({file->buffer, static_cast<std::size_t>(file->len)});
			script.read_text(14);
			const auto type_count = script.read<std::uint32_t>();
			for (auto i = 0u; i < type_count; i++)
			{
				script.read<std::uint32_t>();
				script.read_text(script.read<std::uint32_t>());
			}

			return read_function(script);
		}

		std::string get_folder(const RawFile* file)
		{
			const std::string_view name = file ? file->name : "";
			return std::string(name.substr(0, name.rfind('/') + 1));
		}

		const RawFile* find_script(const std::string& widget, const RawFile* parent)
		{
			const auto file_name = utils::string::to_lower(widget) + ".lua";
			if (const auto* file = parent ? source::find_asset<RawFile>(ASSET_TYPE_RAWFILE, (get_folder(parent) + file_name).data()) : nullptr; file && file->buffer)
			{
				return file;
			}

			const RawFile* result = nullptr;
			db_enum_assets(ASSET_TYPE_RAWFILE, [&](void* header)
			{
				const auto* file = static_cast<const RawFile*>(header);
				if (file->name && file->name[0] != ',' && file->buffer && utils::string::to_lower(file->name).ends_with("/" + file_name))
				{
					result = file;
				}
			});

			return result;
		}

		std::shared_ptr<element> build(const std::string& widget, const RawFile* parent, std::uint32_t depth);

		class machine // runs the constructor of a widget, which has no loops
		{
		public:
			machine(const function& code, const RawFile* file, const std::uint32_t depth)
				: code_(code)
				, file_(file)
				, depth_(depth)
			{
			}

			std::shared_ptr<element> run()
			{
				for (const auto instruction : this->code_.code)
				{
					this->step(instruction);
				}

				return this->root_;
			}

		private:
			const function& code_;
			const RawFile* file_;
			std::uint32_t depth_;
			std::shared_ptr<element> root_;
			std::array<value, 1024> registers_{};
			std::uint32_t top_ = 0;

			const value& constant(const std::uint32_t index) const
			{
				return this->code_.constants.at(index);
			}

			void step(const std::uint32_t instruction)
			{
				const auto a = instruction & 0xFF;
				const auto c = instruction >> 8 & 0x1FF;
				const auto b = instruction >> 17 & 0xFF;
				const auto bx = instruction >> 8 & 0x1FFFF;
				auto& slot = this->registers_[a];
				switch (static_cast<opcode>(instruction >> 25))
				{
				case opcode::get_global:
					slot = {.type = value::kind::global, .text = this->constant(bx).text};
					break;
				case opcode::get_field:
				case opcode::get_field_r1:
				case opcode::get_field_slot:
					slot = get_field(this->registers_[b], this->constant(c & 0xFF).text);
					break;
				case opcode::self:
				{
					const auto object = this->registers_[b];
					this->registers_[a + 1] = object;
					slot = {.type = value::kind::method, .text = this->constant(c & 0xFF).text, .object = object.object};
					break;
				}
				case opcode::move:
					slot = value(this->registers_[b]);
					break;
				case opcode::load_k:
					slot = this->constant(bx);
					break;
				case opcode::load_bool:
					slot = {.type = value::kind::number, .number = static_cast<float>(b)};
					break;
				case opcode::load_nil:
					std::fill(this->registers_.begin() + a, this->registers_.begin() + std::max(a, b) + 1, value{});
					break;
				case opcode::set_field:
				case opcode::set_field_r1:
					if (const auto& child = c & 0x100 ? this->constant(c & 0xFF) : this->registers_[c]; slot.object && child.object)
					{
						slot.object->fields[this->constant(b).text] = child.object;
					}
					break;
				case opcode::call_i:
				case opcode::call_i_r1:
				case opcode::call_c:
				case opcode::call_m:
				case opcode::call:
				{
					const auto count = b ? b - 1 : this->top_ - std::min(this->top_, a + 1);
					const std::vector arguments(this->registers_.begin() + a + 1, this->registers_.begin() + a + 1 + count);
					slot = this->invoke(value(slot), arguments);
					this->top_ = a + 1;
					break;
				}
				case opcode::get_up_value:
				case opcode::new_table:
				case opcode::closure:
					slot = {};
					break;
				}
			}

			static value get_field(const value& from, const std::string& name)
			{
				if (from.type == value::kind::global)
				{
					return {.type = value::kind::global, .text = from.text + "." + name};
				}

				const auto field = from.object ? from.object->fields.find(name) : decltype(from.object->fields.end()){};
				return from.object && field != from.object->fields.end() ? value{.type = value::kind::object, .object = field->second} : value{};
			}

			value invoke(const value& callee, const std::vector<value>& arguments)
			{
				if (callee.type == value::kind::method)
				{
					if (callee.object && !arguments.empty())
					{
						call_method(*callee.object, callee.text, std::span(arguments).subspan(1));
					}
					return {};
				}

				if (callee.type != value::kind::global)
				{
					return {};
				}

				if (callee.text == "RegisterImage" || callee.text.ends_with("GetCachedMaterial"))
				{
					return arguments.empty() ? value{} : arguments.front();
				}

				if (!callee.text.ends_with(".new"))
				{
					return {};
				}

				const auto type = callee.text.substr(0, callee.text.size() - 4);
				auto created = type.starts_with("CoD.") ? build(type.substr(4), this->file_, this->depth_ + 1) : std::make_shared<element>();
				if (!this->root_)
				{
					this->root_ = created;
				}
				return {.type = value::kind::object, .object = std::move(created)};
			}

			static void call_method(element& object, const std::string_view name, const std::span<const value> arguments)
			{
				const auto number = [&](const std::size_t index) { return index < arguments.size() ? arguments[index].number : 0.0f; };
				const auto read_axis = [&] { return axis{number(0) != 0.0f, number(1) != 0.0f, number(2), number(3)}; };
				if (name == "setLeftRight")
				{
					object.x = read_axis();
				}
				else if (name == "setTopBottom")
				{
					object.y = read_axis();
				}
				else if (name == "setRGB")
				{
					object.color = {number(0), number(1), number(2)};
				}
				else if (name == "setAlpha")
				{
					object.alpha = number(0);
				}
				else if (name == "setScale")
				{
					object.scale = number(0);
				}
				else if (name == "setXRot" || name == "setYRot" || name == "setZRot")
				{
					object.rotation[name[3] - 'X'] = number(0);
				}
				else if (name == "setImage" && !arguments.empty())
				{
					object.image = arguments.front().text;
				}
				else if (name == "setMaterial" && !arguments.empty())
				{
					object.adds = arguments.front().text == "ui_add";
				}
				else if (name == "setUI3DWindow")
				{
					object.is_window = true;
				}
				else if (name == "addElement" && !arguments.empty() && arguments.front().object)
				{
					object.children.emplace_back(arguments.front().object);
				}
			}
		};

		std::shared_ptr<element> build(const std::string& widget, const RawFile* parent, const std::uint32_t depth)
		{
			constexpr auto max_depth = 8u;
			const auto* file = depth < max_depth ? find_script(widget, parent) : nullptr;
			if (!file)
			{
				throw std::runtime_error(std::format("the script of widget \"{}\" is not loaded", widget));
			}

			const auto script = read_script(file);
			if (script.children.empty())
			{
				throw std::runtime_error(std::format("widget \"{}\" has no constructor", widget));
			}

			auto root = machine(script.children.front(), file, depth).run();
			if (!root)
			{
				throw std::runtime_error(std::format("widget \"{}\" creates nothing", widget));
			}

			return root;
		}

		std::pair<float, float> place(const axis& value, const float size) // LUI anchors: low edge, high edge, neither is the center, both stretch
		{
			if (value.from_low && value.from_high)
			{
				return {value.low, size + value.high};
			}

			const auto origin = value.from_low ? 0.0f : value.from_high ? size : size * 0.5f;
			return {origin + value.low, origin + value.high};
		}

		struct window
		{
			const element* root = nullptr;
			std::array<float, 2> size{};
		};

		std::optional<window> find_window(const element& from, const std::array<float, 2>& parent_size)
		{
			const auto [left, right] = place(from.x, parent_size[0]);
			const auto [top, bottom] = place(from.y, parent_size[1]);
			const std::array size{right - left, bottom - top};
			if (from.is_window)
			{
				return window{&from, size};
			}

			for (const auto& child : from.children)
			{
				if (const auto found = find_window(*child, size))
				{
					return found;
				}
			}

			return {};
		}

		struct transform // picture = rows * (x, y, 1)
		{
			std::array<float, 3> u{1.0f, 0.0f, 0.0f};
			std::array<float, 3> v{0.0f, 1.0f, 0.0f};

			transform operator*(const transform& inner) const
			{
				const auto combine = [&](const std::array<float, 3>& row)
				{
					return std::array{row[0] * inner.u[0] + row[1] * inner.v[0], row[0] * inner.u[1] + row[1] * inner.v[1],
						row[0] * inner.u[2] + row[1] * inner.v[2] + row[2]};
				};
				return {combine(this->u), combine(this->v)};
			}
		};

		struct canvas
		{
			picture result;

			void draw_image(const element& source_element, const transform& to_picture, const std::array<float, 2>& size, const std::array<float, 3>& color, const float alpha)
			{
				const auto* asset = source::find_asset<GfxImage>(ASSET_TYPE_IMAGE, source_element.image.data());
				const auto decoded = asset ? source::material_texture::decode(asset) : nullptr;
				if (!decoded)
				{
					throw std::runtime_error(std::format("its image \"{}\" is not loaded", source_element.image));
				}

				const source::material_texture::texture texture(decoded, source::material_texture::address_mode::clamp, source::material_texture::address_mode::clamp);
				const auto determinant = to_picture.u[0] * to_picture.v[1] - to_picture.u[1] * to_picture.v[0];
				if (std::abs(determinant) < 1e-6f || size[0] <= 0.0f || size[1] <= 0.0f)
				{
					return;
				}

				for (auto y = 0u; y < this->result.size; y++)
				{
					for (auto x = 0u; x < this->result.size; x++)
					{
						const auto dx = static_cast<float>(x) + 0.5f - to_picture.u[2];
						const auto dy = static_cast<float>(y) + 0.5f - to_picture.v[2];
						const auto s = (dx * to_picture.v[1] - dy * to_picture.u[1]) / determinant / size[0];
						const auto t = (dy * to_picture.u[0] - dx * to_picture.v[0]) / determinant / size[1];
						if (s < 0.0f || s > 1.0f || t < 0.0f || t > 1.0f)
						{
							continue;
						}

						float texel[4]{};
						texture.sample(s, t, 0.0f, 0, 0, texel);
						this->blend(x, y, texel, color, texel[3] * alpha, source_element.adds);
					}
				}
			}

			void blend(const std::uint32_t x, const std::uint32_t y, const float (&texel)[4], const std::array<float, 3>& color, const float alpha, const bool adds)
			{
				auto* out = &this->result.texels[(static_cast<std::size_t>(y) * this->result.size + x) * 4];
				const auto keep = adds ? 1.0f : 1.0f - alpha;
				for (auto i = 0; i < 3; i++)
				{
					out[i] = std::min(texel[i] * color[i] * alpha + out[i] * keep, 1.0f);
				}
				out[3] = std::min(alpha + out[3] * (1.0f - alpha), 1.0f);
			}

			void draw(const element& item, const transform& parent, const std::array<float, 2>& parent_size, std::array<float, 3> color, float alpha)
			{
				alpha *= item.alpha;
				if (alpha <= 0.0f)
				{
					return;
				}

				for (auto i = 0; i < 3; i++)
				{
					color[i] *= item.color[i];
				}

				const auto [left, right] = place(item.x, parent_size[0]);
				const auto [top, bottom] = place(item.y, parent_size[1]);
				const std::array size{right - left, bottom - top};
				const auto angle = DirectX::XMConvertToRadians(item.rotation[2]);
				const auto width = item.scale * std::cos(DirectX::XMConvertToRadians(item.rotation[1]));
				const auto height = item.scale * std::cos(DirectX::XMConvertToRadians(item.rotation[0]));
				const transform to_center{{1.0f, 0.0f, (left + right) * 0.5f}, {0.0f, 1.0f, (top + bottom) * 0.5f}};
				const transform turn{{std::cos(angle) * width, std::sin(angle) * height, 0.0f}, {-std::sin(angle) * width, std::cos(angle) * height, 0.0f}};
				const transform from_center{{1.0f, 0.0f, size[0] * -0.5f}, {0.0f, 1.0f, size[1] * -0.5f}};
				const auto own = parent * to_center * turn * from_center;
				if (!item.image.empty())
				{
					this->draw_image(item, own, size, color, alpha);
				}

				for (const auto& child : item.children)
				{
					this->draw(*child, own, size, color, alpha);
				}
			}
		};
	}

	std::optional<picture> draw(const std::string& name)
	{
		const auto root = build(name, nullptr, 0);
		const auto found = find_window(*root, {}).value_or(window{root.get(), {root->x.high - root->x.low, root->y.high - root->y.low}});
		const auto [width, height] = found.size;
		if (width <= 0.0f || height <= 0.0f)
		{
			throw std::runtime_error(std::format("widget \"{}\" has no size", name));
		}

		auto shown = *found.root;
		shown.x = {true, false, 0.0f, width};
		shown.y = {true, false, 0.0f, height};
		canvas output{{picture_size, std::vector<float>(static_cast<std::size_t>(picture_size) * picture_size * 4)}};
		const transform to_picture{{static_cast<float>(picture_size) / width, 0.0f, 0.0f}, {0.0f, static_cast<float>(picture_size) / height, 0.0f}};
		output.draw(shown, to_picture, {width, height}, {1.0f, 1.0f, 1.0f}, 1.0f);
		const auto is_empty = std::ranges::none_of(output.result.texels, [](const float texel) { return texel > 0.0f; });
		return is_empty ? std::nullopt : std::optional(std::move(output.result));
	}
}

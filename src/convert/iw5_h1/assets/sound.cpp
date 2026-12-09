#include <std_include.hpp>

#include "../include.hpp"
#include "sound.hpp"

#include <formats/iwd.hpp>

namespace zonetool::iw5::converter::h1
{
	namespace sound
	{
		namespace
		{
			std::unordered_set<std::string> dumped;

			void write(const std::string& path, const void* data, const std::size_t size)
			{
				auto file = filesystem::file(path);
				file.open("wb");
				file.write(data, size, 1);
				file.close();
			}

			template <typename T>
			void append(std::string& buffer, const T value)
			{
				buffer.append(reinterpret_cast<const char*>(&value), sizeof(value));
			}

			std::string wave_file(const zonetool::iw5::AILSOUNDINFO& info, const char* data)
			{
				const auto format = static_cast<std::uint16_t>(info.format);
				const auto channels = static_cast<std::uint16_t>(info.channels);
				const auto bits = static_cast<std::uint16_t>(info.bits);
				const auto adpcm = format == 0x11;
				const auto block_align = adpcm ? static_cast<std::uint16_t>(info.block_size)
					: static_cast<std::uint16_t>(channels * bits / 8);
				const auto samples_per_block = adpcm ? (block_align - 4u * channels) * 8u / (4u * channels) + 1u : 1u;
				const auto byte_rate = info.rate * block_align / samples_per_block;

				std::string fmt;
				append(fmt, format);
				append(fmt, channels);
				append(fmt, info.rate);
				append(fmt, byte_rate);
				append(fmt, block_align);
				append(fmt, bits);
				if (adpcm)
				{
					append(fmt, static_cast<std::uint16_t>(2));
					append(fmt, static_cast<std::uint16_t>(samples_per_block));
				}

				std::string file = "RIFF";
				append(file, static_cast<std::uint32_t>(4 + 8 + fmt.size() + 8 + info.data_len));
				file += "WAVEfmt ";
				append(file, static_cast<std::uint32_t>(fmt.size()));
				file += fmt;
				file += "data";
				append(file, info.data_len);
				file.append(data, info.data_len);
				return file;
			}
		}

		void dump_loaded(zonetool::iw5::LoadedSound* asset)
		{
			const std::string name = asset->name.get();
			if (!dumped.insert("loaded/" + name).second || !asset->sound.data)
			{
				return;
			}

			const auto wave = wave_file(asset->sound.info, asset->sound.data.get());
			write("m3info/loaded_sound/" + name + (name.ends_with(".wav") ? "" : ".wav"), wave.data(), wave.size());
		}

		void dump(zonetool::iw5::snd_alias_list_t* asset)
		{
			const std::string name = asset->aliasName.get();
			if (!dumped.insert(name).second)
			{
				return;
			}

			auto entries = nlohmann::ordered_json::array();
			for (auto i = 0; i < asset->count; i++)
			{
				const auto& alias = asset->head.get()[i];
				nlohmann::ordered_json entry;
				entry["aliasName"] = alias.aliasName ? alias.aliasName.get() : "";
				entry["secondaryAliasName"] = alias.secondaryAliasName ? alias.secondaryAliasName.get() : "";
				entry["chainAliasName"] = alias.chainAliasName ? alias.chainAliasName.get() : "";
				entry["mixerGroup"] = alias.mixerGroup ? alias.mixerGroup.get() : "";
				entry["sequence"] = alias.sequence;
				entry["volMin"] = alias.volMin;
				entry["volMax"] = alias.volMax;
				entry["volModIndex"] = alias.volModIndex;
				entry["pitchMin"] = alias.pitchMin;
				entry["pitchMax"] = alias.pitchMax;
				entry["distMin"] = alias.distMin;
				entry["distMax"] = alias.distMax;
				entry["velocityMin"] = alias.velocityMin;
				entry["flags"] = alias.flags.intValue;
				entry["looping"] = alias.flags.looping;
				entry["type"] = alias.flags.type;
				entry["channel"] = alias.flags.channel;
				entry["masterPriority"] = alias.masterPriority;
				entry["masterPercentage"] = alias.masterPercentage;
				entry["slavePercentage"] = alias.slavePercentage;
				entry["probability"] = alias.probability;
				entry["lfePercentage"] = alias.lfePercentage;
				entry["centerPercentage"] = alias.centerPercentage;
				entry["startDelay"] = alias.startDelay;
				entry["envelopMin"] = alias.envelopMin;
				entry["envelopMax"] = alias.envelopMax;
				entry["envelopPercentage"] = alias.envelopPercentage;
				entry["volumeFalloffCurve"] = alias.volumeFalloffCurve ? alias.volumeFalloffCurve->filename.get() : "";

				const auto file = alias.soundFile.get();
				if (file && file->type == zonetool::iw5::SAT_LOADED && file->u.loadSnd)
				{
					entry["file"] = std::string("loaded/") + file->u.loadSnd->name.get();
					dump_loaded(file->u.loadSnd.get());
				}
				else if (file && file->u.streamSnd.name)
				{
					const auto dir = file->u.streamSnd.dir ? file->u.streamSnd.dir.get() : "";
					const auto path = std::format("sound/{}/{}", dir, file->u.streamSnd.name.get());
					entry["file"] = "streamed/" + path;
					if (dumped.insert(path).second)
					{
						const auto data = iwd::read_file(path);
						if (!data.empty())
						{
							write("m3info/" + path, data.data(), data.size());
						}
					}
				}

				entries.push_back(entry);
			}

			nlohmann::ordered_json info;
			info["aliasName"] = name;
			info["entries"] = entries;
			const auto text = info.dump(4);
			write("m3info/sounds/" + name + ".json", text.data(), text.size());
		}
	}
}

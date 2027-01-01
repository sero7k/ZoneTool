#include <std_include.hpp>
#include "audio_file.hpp"

#include <h1/assets/loadedsound.hpp>

#include <FLAC/stream_encoder.h>

namespace zonetool::h1::converter::t7::sound::audio_file
{
	namespace
	{
		struct samples
		{
			std::string_view data; // 16 bit
			std::uint32_t rate;
			std::uint32_t channels;
		};

		const LoadedSound* find_loaded(const LoadedSound* asset)
		{
			if (!asset || !asset->name || asset->name[0] != ',')
			{
				return asset;
			}

			return static_cast<const LoadedSound*>(db_find_asset(ASSET_TYPE_LOADED_SOUND, asset->name + 1));
		}

		const StreamFileName* find_stream(const SoundFile& file)
		{
			switch (file.type)
			{
			case SAT_STREAMED:
				return &file.u.streamSnd.filename;
			case SAT_PRIMED:
				return &file.u.primedSnd.streamedPart;
			default:
				const auto* loaded = find_loaded(file.u.loadSnd);
				return loaded && loaded->filename.fileIndex ? &loaded->filename : nullptr;
			}
		}

		FLAC__StreamEncoderWriteStatus append(const FLAC__StreamEncoder*, const FLAC__byte buffer[], const std::size_t bytes, unsigned, unsigned, void* output)
		{
			static_cast<std::string*>(output)->append(reinterpret_cast<const char*>(buffer), bytes);
			return FLAC__STREAM_ENCODER_WRITE_STATUS_OK;
		}

		std::optional<std::string> encode(const samples& source)
		{
			const auto count = source.data.size() / sizeof(std::int16_t);
			std::vector<FLAC__int32> values(count);
			for (std::size_t i = 0; i < count; i++)
			{
				std::int16_t value{};
				std::memcpy(&value, source.data.data() + i * sizeof(value), sizeof(value));
				values[i] = value;
			}

			constexpr auto stock_block_size = 1024u;
			const auto frames = static_cast<unsigned int>(count / source.channels);
			const std::unique_ptr<FLAC__StreamEncoder, decltype(&FLAC__stream_encoder_delete)> encoder(FLAC__stream_encoder_new(), FLAC__stream_encoder_delete);
			FLAC__stream_encoder_set_channels(encoder.get(), source.channels);
			FLAC__stream_encoder_set_bits_per_sample(encoder.get(), 16);
			FLAC__stream_encoder_set_sample_rate(encoder.get(), source.rate);
			FLAC__stream_encoder_set_compression_level(encoder.get(), 5);
			FLAC__stream_encoder_set_blocksize(encoder.get(), stock_block_size);
			FLAC__stream_encoder_set_total_samples_estimate(encoder.get(), frames);

			std::string output;
			const auto started = FLAC__stream_encoder_init_stream(encoder.get(), append, nullptr, nullptr, nullptr, &output) == FLAC__STREAM_ENCODER_INIT_STATUS_OK;
			const auto done = started && FLAC__stream_encoder_process_interleaved(encoder.get(), values.data(), frames) && FLAC__stream_encoder_finish(encoder.get());
			return done ? std::optional(output) : std::nullopt;
		}

		template <typename T>
		T read_value(const std::string_view data, const std::size_t offset)
		{
			T value{};
			if (offset + sizeof(T) <= data.size())
			{
				std::memcpy(&value, data.data() + offset, sizeof(T));
			}

			return value;
		}

		std::optional<samples> read_wave(const std::string_view data)
		{
			samples result{};
			auto bits = 0u;
			for (std::size_t offset = 12; offset + 8 <= data.size();)
			{
				const auto kind = data.substr(offset, 4);
				const auto size = read_value<std::uint32_t>(data, offset + 4);
				if (kind == "fmt ")
				{
					result.channels = read_value<std::uint16_t>(data, offset + 10);
					result.rate = read_value<std::uint32_t>(data, offset + 12);
					bits = read_value<std::uint16_t>(data, offset + 22);
				}
				else if (kind == "data")
				{
					result.data = data.substr(offset + 8, size);
				}

				offset += 8 + size + (size & 1);
			}

			return bits == 16 && result.channels && !result.data.empty() ? std::optional(result) : std::nullopt;
		}

		std::optional<std::string> read_data(const snd_alias_t& alias)
		{
			if (const auto* stream = find_stream(*alias.soundFile))
			{
				auto data = loaded_sound::read_stream_file(*stream);
				if (!data || data->starts_with("fLaC"))
				{
					return data;
				}

				const auto wave = read_wave(*data);
				return wave ? encode(*wave) : std::nullopt;
			}

			const auto* loaded = find_loaded(alias.soundFile->u.loadSnd);
			if (!loaded || !loaded->info.data)
			{
				return {};
			}

			const std::string_view data(loaded->info.data, loaded->info.loadedSize);
			if (data.starts_with("fLaC"))
			{
				return std::string(data);
			}

			return loaded->info.numBits == 16 && loaded->info.channels ? encode({data, loaded->info.sampleRate, loaded->info.channels}) : std::nullopt;
		}
	}

	std::string find_name(const snd_alias_t& alias)
	{
		const auto* loaded = alias.soundFile && alias.soundFile->type == SAT_LOADED ? alias.soundFile->u.loadSnd : nullptr;
		if (!loaded || !loaded->name)
		{
			return std::format("streamed\\{}_{}", alias.aliasName, alias.sequence);
		}

		std::string name(loaded->name + (loaded->name[0] == ','));
		std::ranges::replace(name, '/', '\\');
		return name;
	}

	std::optional<audio> read(const snd_alias_t& alias)
	{
		auto data = alias.soundFile ? read_data(alias) : std::nullopt;
		return data ? std::optional(audio{find_name(alias), std::move(*data)}) : std::nullopt;
	}
}

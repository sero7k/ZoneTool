#include <std_include.hpp>

#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

#include "image_compress.hpp"

#include "../parallel.hpp"
#include "../timing.hpp"
#include "../zonetool.hpp"

#include <BCDirectCompute.h>
#include <utils/flags.hpp>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

namespace image_compress
{
	namespace
	{
		struct gpu_context
		{
			Microsoft::WRL::ComPtr<ID3D11Device> device;
			DirectX::GPUCompressBC compressor;
			bool ready = false;
		};

		std::unique_ptr<gpu_context> create_gpu_context()
		{
			auto context = std::make_unique<gpu_context>();
			auto& res = *context;
			if (utils::flags::has_flag("no_gpu"))
			{
				return context;
			}

			Microsoft::WRL::ComPtr<IDXGIFactory1> factory;
			Microsoft::WRL::ComPtr<IDXGIAdapter1> best_adapter;
			DXGI_ADAPTER_DESC1 best_desc{};
			if (SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))))
			{
				Microsoft::WRL::ComPtr<IDXGIAdapter1> adapter;
				for (UINT i = 0; factory->EnumAdapters1(i, &adapter) != DXGI_ERROR_NOT_FOUND; ++i)
				{
					DXGI_ADAPTER_DESC1 desc{};
					if (SUCCEEDED(adapter->GetDesc1(&desc)) && !(desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE))
					{
						if (!best_adapter || desc.DedicatedVideoMemory > best_desc.DedicatedVideoMemory)
						{
							best_adapter = adapter;
							best_desc = desc;
						}
					}
					adapter.Reset();
				}
			}

			HRESULT hr = E_FAIL;
			if (best_adapter)
			{
				hr = D3D11CreateDevice(best_adapter.Get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr, 0, nullptr, 0,
					D3D11_SDK_VERSION, &res.device, nullptr, nullptr);
			}
			if (FAILED(hr))
			{
				hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0,
					D3D11_SDK_VERSION, &res.device, nullptr, nullptr);
			}
			if (FAILED(hr) || !res.device)
			{
				res.device.Reset();
				return context;
			}

			if (FAILED(res.compressor.Initialize(res.device.Get())))
			{
				res.device.Reset();
				return context;
			}

			Microsoft::WRL::ComPtr<IDXGIDevice> dxgi_device;
			Microsoft::WRL::ComPtr<IDXGIAdapter> adapter;
			DXGI_ADAPTER_DESC desc{};
			if (SUCCEEDED(res.device.As(&dxgi_device)))
			{
				dxgi_device->SetGPUThreadPriority(-7);
				if (SUCCEEDED(dxgi_device->GetAdapter(&adapter)) && SUCCEEDED(adapter->GetDesc(&desc)))
				{
					ZONETOOL_INFO("Compressing BC6H and BC7 images on GPU: %ls (%.0f MB VRAM, low priority)",
						desc.Description, static_cast<double>(desc.DedicatedVideoMemory) / (1024.0 * 1024.0));
				}
				else
				{
					ZONETOOL_INFO("Compressing BC6H and BC7 images on the GPU (low priority)");
				}
			}
			else
			{
				ZONETOOL_INFO("Compressing BC6H and BC7 images on the GPU");
			}

			res.ready = true;
			return context;
		}

		std::unique_ptr<gpu_context>& get_gpu_context()
		{
			static auto context = create_gpu_context();
			return context;
		}

		struct compress_bucket
		{
			std::uint64_t calls = 0;
			std::uint64_t mips = 0;
			std::uint64_t texels = 0;
			std::uint64_t ns = 0;
		};

		std::mutex g_stats_mutex;
		std::unordered_map<std::string, compress_bucket> g_stats;

		const char* format_name(const DXGI_FORMAT format)
		{
			switch (format)
			{
			case DXGI_FORMAT_BC1_UNORM: return "BC1_UNORM";
			case DXGI_FORMAT_BC1_UNORM_SRGB: return "BC1_UNORM_SRGB";
			case DXGI_FORMAT_BC2_UNORM: return "BC2_UNORM";
			case DXGI_FORMAT_BC3_UNORM: return "BC3_UNORM";
			case DXGI_FORMAT_BC3_UNORM_SRGB: return "BC3_UNORM_SRGB";
			case DXGI_FORMAT_BC4_UNORM: return "BC4_UNORM";
			case DXGI_FORMAT_BC5_UNORM: return "BC5_UNORM";
			case DXGI_FORMAT_BC5_SNORM: return "BC5_SNORM";
			case DXGI_FORMAT_BC6H_UF16: return "BC6H_UF16";
			case DXGI_FORMAT_BC7_UNORM: return "BC7_UNORM";
			case DXGI_FORMAT_BC7_UNORM_SRGB: return "BC7_UNORM_SRGB";
			default: return "OTHER";
			}
		}

		void record_stat(const char* device, const DXGI_FORMAT format, const DirectX::ScratchImage& source, const std::uint64_t ns)
		{
			std::uint64_t texels = 0;
			for (auto i = 0u; i < source.GetImageCount(); i++)
			{
				const auto& img = source.GetImages()[i];
				texels += static_cast<std::uint64_t>(img.width) * img.height;
			}

			const auto key = std::format("{} {}", device, format_name(format));
			std::lock_guard lock(g_stats_mutex);
			auto& entry = g_stats[key];
			entry.calls += 1;
			entry.mips += source.GetImageCount();
			entry.texels += texels;
			entry.ns += ns;
		}

		std::optional<DirectX::ScratchImage> compress_with(gpu_context& ctx, const DirectX::ScratchImage& source, const DXGI_FORMAT format, const DirectX::TEX_COMPRESS_FLAGS flags, HRESULT& result)
		{
			auto metadata = source.GetMetadata();
			if (DirectX::IsCompressed(metadata.format) || !DirectX::IsValid(metadata.format))
			{
				return {};
			}
			metadata.format = format;

			DirectX::ScratchImage compressed;
			if (FAILED(result = compressed.Initialize(metadata)))
			{
				return {};
			}

			const auto count = source.GetImageCount();
			const auto* src_images = source.GetImages();
			const auto* dst_images = compressed.GetImages();

			for (std::size_t i = 0; i < count; i++)
			{
				const auto& src_img = src_images[i];
				const auto& dst_img = dst_images[i];

				if (src_img.width * src_img.height <= 256)
				{
					DirectX::ScratchImage tiny;
					if (SUCCEEDED(DirectX::Compress(src_img, format, flags, DirectX::TEX_THRESHOLD_DEFAULT, tiny)))
					{
						std::memcpy(dst_img.pixels, tiny.GetPixels(), std::min(dst_img.slicePitch, tiny.GetPixelsSize()));
						continue;
					}
				}

				if (FAILED(result = ctx.compressor.Prepare(src_img.width, src_img.height, flags, format, DirectX::TEX_ALPHA_WEIGHT_DEFAULT)))
				{
					return {};
				}

				const auto target_src_fmt = ctx.compressor.GetSourceFormat();
				const auto srgb_out = (flags & DirectX::TEX_COMPRESS_SRGB_OUT) ? DirectX::MakeSRGB(target_src_fmt) : target_src_fmt;
				const auto srgb_in = (flags & DirectX::TEX_COMPRESS_SRGB_IN) ? DirectX::MakeSRGB(src_img.format) : src_img.format;

				if (srgb_in == srgb_out)
				{
					if (FAILED(result = ctx.compressor.Compress(src_img, dst_img)))
					{
						return {};
					}
				}
				else
				{
					DirectX::ScratchImage converted;
					const auto filter = static_cast<DirectX::TEX_FILTER_FLAGS>((flags & DirectX::TEX_FILTER_SRGB_MASK) | DirectX::TEX_FILTER_FORCE_NON_WIC);
					if (FAILED(result = DirectX::Convert(src_img, srgb_out, filter, DirectX::TEX_THRESHOLD_DEFAULT, converted)))
					{
						return {};
					}
					if (FAILED(result = ctx.compressor.Compress(*converted.GetImage(0, 0, 0), dst_img)))
					{
						return {};
					}
				}
			}

			return compressed;
		}

		std::optional<DirectX::ScratchImage> compress_on_gpu(const DirectX::ScratchImage& source, const DXGI_FORMAT format, const DirectX::TEX_COMPRESS_FLAGS flags)
		{
			static std::mutex mutex;

			if (format != DXGI_FORMAT_BC7_UNORM && format != DXGI_FORMAT_BC7_UNORM_SRGB
				&& format != DXGI_FORMAT_BC6H_UF16 && format != DXGI_FORMAT_BC6H_SF16)
			{
				return {};
			}

			std::lock_guard lock(mutex);
			auto& context = get_gpu_context();
			for (auto attempt = 0; attempt < 3 && context->ready; attempt++)
			{
				HRESULT result = E_INVALIDARG;
				if (auto compressed = compress_with(*context, source, format, flags, result))
				{
					return compressed;
				}

				const auto& metadata = source.GetMetadata();
				ZONETOOL_WARNING("GPU compression of a %zux%zu image failed (0x%08X, device 0x%08X), a new device is made", metadata.width, metadata.height,
					static_cast<unsigned int>(result), static_cast<unsigned int>(context->device->GetDeviceRemovedReason()));
				context.reset();
				context = create_gpu_context();
			}

			return {};
		}
	}

	void print_and_reset_stats()
	{
		std::vector<std::pair<std::string, compress_bucket>> entries;
		{
			std::lock_guard lock(g_stats_mutex);
			if (g_stats.empty())
			{
				return;
			}
			entries.assign(g_stats.begin(), g_stats.end());
			g_stats.clear();
		}

		std::sort(entries.begin(), entries.end(), [](const auto& a, const auto& b)
		{
			return a.second.ns > b.second.ns;
		});

		std::uint64_t total_ns = 0;
		for (const auto& [name, stat] : entries)
		{
			total_ns += stat.ns;
		}

		ZONETOOL_INFO("=== image_compress summary (total %.2fs) ===", static_cast<double>(total_ns) / 1e9);
		for (const auto& [name, stat] : entries)
		{
			ZONETOOL_INFO("  %-24s %8.2fs  (%llu calls, %llu mips, %.2f Mpix)",
				name.c_str(),
				static_cast<double>(stat.ns) / 1e9,
				static_cast<unsigned long long>(stat.calls),
				static_cast<unsigned long long>(stat.mips),
				static_cast<double>(stat.texels) / 1e6);
		}
	}

	std::optional<DirectX::ScratchImage> compress(const DirectX::ScratchImage& source, const DXGI_FORMAT format, const DirectX::TEX_COMPRESS_FLAGS flags)
	{
		const auto start = zonetool::timing::clock::now();
		if (auto compressed = compress_on_gpu(source, format, flags))
		{
			const auto ns = static_cast<std::uint64_t>(
				std::chrono::duration_cast<std::chrono::nanoseconds>(zonetool::timing::clock::now() - start).count());
			record_stat("GPU", format, source, ns);
			return compressed;
		}

		auto metadata = source.GetMetadata();
		metadata.format = format;

		DirectX::ScratchImage compressed;
		if (FAILED(compressed.Initialize(metadata)))
		{
			return {};
		}

		std::vector<std::pair<std::size_t, std::size_t>> strips;
		for (auto index = 0u; index < source.GetImageCount(); index++)
		{
			for (auto row = 0u; row < source.GetImages()[index].height; row += 64)
			{
				strips.emplace_back(index, row);
			}
		}

		std::atomic_bool failed{};
		zonetool::parallel::for_each(strips.size(), 1, [&](const std::size_t begin, const std::size_t end)
		{
			for (auto strip = begin; strip < end; strip++)
			{
				const auto [index, row] = strips[strip];
				const auto& image = source.GetImages()[index];
				auto part = image;
				part.height = std::min<std::size_t>(64, image.height - row);
				part.slicePitch = image.rowPitch * part.height;
				part.pixels = image.pixels + image.rowPitch * row;

				DirectX::ScratchImage result;
				if (FAILED(DirectX::Compress(part, format, flags, DirectX::TEX_THRESHOLD_DEFAULT, result)))
				{
					failed = true;
					continue;
				}

				const auto& target_image = compressed.GetImages()[index];
				std::memcpy(target_image.pixels + target_image.rowPitch * (row / 4), result.GetPixels(), result.GetPixelsSize());
			}
		});

		if (failed)
		{
			return {};
		}

		const auto ns = static_cast<std::uint64_t>(
			std::chrono::duration_cast<std::chrono::nanoseconds>(zonetool::timing::clock::now() - start).count());
		record_stat("CPU", format, source, ns);
		return compressed;
	}
}

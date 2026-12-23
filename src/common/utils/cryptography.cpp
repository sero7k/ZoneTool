#include "string.hpp"
#include "cryptography.hpp"
#include "win_include.hpp"
#include <gsl/gsl>
#include <zlib.h>

#include <immintrin.h>
#include <intrin.h>

#undef max
using namespace std::string_literals;

/// http://www.opensource.apple.com/source/CommonCrypto/CommonCrypto-55010/Source/libtomcrypt/doc/libTomCryptDoc.pdf

namespace utils::cryptography
{
	namespace
	{
		struct __
		{
			__()
			{
				ltc_mp = ltm_desc;

				register_cipher(&aes_desc);
				register_cipher(&des3_desc);

				register_prng(&sprng_desc);
				register_prng(&fortuna_desc);
				register_prng(&yarrow_desc);

				register_hash(&sha1_desc);
				register_hash(&sha256_desc);
				register_hash(&sha512_desc);
			}
		} ___;

		[[maybe_unused]] const char* cs(const uint8_t* data)
		{
			return reinterpret_cast<const char*>(data);
		}

		[[maybe_unused]] char* cs(uint8_t* data)
		{
			return reinterpret_cast<char*>(data);
		}

		[[maybe_unused]] const uint8_t* cs(const char* data)
		{
			return reinterpret_cast<const uint8_t*>(data);
		}

		[[maybe_unused]] uint8_t* cs(char* data)
		{
			return reinterpret_cast<uint8_t*>(data);
		}

		[[maybe_unused]] unsigned long ul(const size_t value)
		{
			return static_cast<unsigned long>(value);
		}

		class prng
		{
		public:
			prng(const ltc_prng_descriptor& descriptor, const bool autoseed = true)
				: state_(std::make_unique<prng_state>())
				  , descriptor_(descriptor)
			{
				this->id_ = register_prng(&descriptor);
				if (this->id_ == -1)
				{
					throw std::runtime_error("PRNG "s + this->descriptor_.name + " could not be registered!");
				}

				if (autoseed)
				{
					this->auto_seed();
				}
				else
				{
					this->descriptor_.start(this->state_.get());
				}
			}

			~prng()
			{
				this->descriptor_.done(this->state_.get());
			}

			prng_state* get_state() const
			{
				this->descriptor_.ready(this->state_.get());
				return this->state_.get();
			}

			int get_id() const
			{
				return this->id_;
			}

			void add_entropy(const void* data, const size_t length) const
			{
				this->descriptor_.add_entropy(static_cast<const uint8_t*>(data), ul(length), this->state_.get());
			}

			void read(void* data, const size_t length) const
			{
				this->descriptor_.read(static_cast<unsigned char*>(data), ul(length), this->get_state());
			}

		private:
			int id_;
			std::unique_ptr<prng_state> state_;
			const ltc_prng_descriptor& descriptor_;

			void auto_seed() const
			{
				rng_make_prng(128, this->id_, this->state_.get(), nullptr);

				int i[4]; // uninitialized data
				auto* i_ptr = &i;
				this->add_entropy(reinterpret_cast<uint8_t*>(&i), sizeof(i));
				this->add_entropy(reinterpret_cast<uint8_t*>(&i_ptr), sizeof(i_ptr));

				auto t = time(nullptr);
				this->add_entropy(reinterpret_cast<uint8_t*>(&t), sizeof(t));
			}
		};

		const prng prng_(fortuna_desc);
	}

	ecc::key::key()
	{
		ZeroMemory(&this->key_storage_, sizeof(this->key_storage_));
	}

	ecc::key::~key()
	{
		this->free();
	}

	ecc::key::key(key&& obj) noexcept
		: key()
	{
		this->operator=(std::move(obj));
	}

	ecc::key::key(const key& obj)
		: key()
	{
		this->operator=(obj);
	}

	ecc::key& ecc::key::operator=(key&& obj) noexcept
	{
		if (this != &obj)
		{
			std::memmove(&this->key_storage_, &obj.key_storage_, sizeof(this->key_storage_));
			ZeroMemory(&obj.key_storage_, sizeof(obj.key_storage_));
		}

		return *this;
	}

	ecc::key& ecc::key::operator=(const key& obj)
	{
		if (this != &obj && obj.is_valid())
		{
			this->deserialize(obj.serialize(obj.key_storage_.type));
		}

		return *this;
	}

	bool ecc::key::is_valid() const
	{
		return (!memory::is_set(&this->key_storage_, 0, sizeof(this->key_storage_)));
	}

	ecc_key& ecc::key::get()
	{
		return this->key_storage_;
	}

	const ecc_key& ecc::key::get() const
	{
		return this->key_storage_;
	}

	std::string ecc::key::get_public_key() const
	{
		uint8_t buffer[512] = {0};
		unsigned long length = sizeof(buffer);

		if (ecc_ansi_x963_export(&this->key_storage_, buffer, &length) == CRYPT_OK)
		{
			return std::string(cs(buffer), length);
		}

		return {};
	}

	void ecc::key::set(const std::string& pub_key_buffer)
	{
		this->free();

		if (ecc_ansi_x963_import(cs(pub_key_buffer.data()),
		                         ul(pub_key_buffer.size()),
		                         &this->key_storage_) != CRYPT_OK)
		{
			ZeroMemory(&this->key_storage_, sizeof(this->key_storage_));
		}
	}

	void ecc::key::deserialize(const std::string& key)
	{
		this->free();

		if (ecc_import(cs(key.data()), ul(key.size()),
		               &this->key_storage_) != CRYPT_OK
		)
		{
			ZeroMemory(&this->key_storage_, sizeof(this->key_storage_));
		}
	}

	std::string ecc::key::serialize(const int type) const
	{
		uint8_t buffer[4096] = {0};
		unsigned long length = sizeof(buffer);

		if (ecc_export(buffer, &length, type, &this->key_storage_) == CRYPT_OK)
		{
			return std::string(cs(buffer), length);
		}

		return "";
	}

	void ecc::key::free()
	{
		if (this->is_valid())
		{
			ecc_free(&this->key_storage_);
		}

		ZeroMemory(&this->key_storage_, sizeof(this->key_storage_));
	}

	bool ecc::key::operator==(key& key) const
	{
		return (this->is_valid() && key.is_valid() && this->serialize(PK_PUBLIC) == key.serialize(PK_PUBLIC));
	}

	uint64_t ecc::key::get_hash() const
	{
		const auto hash = sha1::compute(this->get_public_key());
		if (hash.size() >= 8)
		{
			return *reinterpret_cast<const uint64_t*>(hash.data());
		}

		return 0;
	}

	ecc::key ecc::generate_key(const int bits)
	{
		key key;
		ecc_make_key(prng_.get_state(), prng_.get_id(), bits / 8, &key.get());

		return key;
	}

	ecc::key ecc::generate_key(const int bits, const std::string& entropy)
	{
		key key{};
		const prng yarrow(yarrow_desc, false);
		yarrow.add_entropy(entropy.data(), entropy.size());

		ecc_make_key(yarrow.get_state(), yarrow.get_id(), bits / 8, &key.get());

		return key;
	}

	std::string ecc::sign_message(const key& key, const std::string& message)
	{
		if (!key.is_valid())
			return "";

		uint8_t buffer[512];
		unsigned long length = sizeof(buffer);

		ltc_ecc_sig_opts opts{};
		opts.type = LTC_ECCSIG_ANSIX962; // set this to the ECC signature type you actually use

		const int err = ecc_sign_hash_v2(
			cs(message.data()),
			ul(message.size()),
			buffer,
			&length,
			&opts,
			&key.get()
		);

		if (err != 0)
			return "";

		return std::string(cs(buffer), length);
	}

	bool ecc::encrypt(const key& key, std::string& data)
	{
		std::string out_data{};
		out_data.resize(std::max(ul(data.size() * 3), ul(0x100)));

		auto out_len = ul(out_data.size());
		auto crypt = [&]()
		{
			return ecc_encrypt_key(cs(data.data()), ul(data.size()), cs(out_data.data()), &out_len,
			                       prng_.get_state(), prng_.get_id(), find_hash("sha512"), &key.get());
		};

		auto res = crypt();

		if (res == CRYPT_BUFFER_OVERFLOW)
		{
			out_data.resize(out_len);
			res = crypt();
		}

		if (res != CRYPT_OK)
		{
			return false;
		}

		out_data.resize(out_len);
		data = std::move(out_data);
		return true;
	}

	bool ecc::decrypt(const key& key, std::string& data)
	{
		std::string out_data{};
		out_data.resize(std::max(ul(data.size() * 3), ul(0x100)));

		auto out_len = ul(out_data.size());
		auto crypt = [&]()
		{
			return ecc_decrypt_key(cs(data.data()), ul(data.size()), cs(out_data.data()), &out_len, &key.get());
		};

		auto res = crypt();

		if (res == CRYPT_BUFFER_OVERFLOW)
		{
			out_data.resize(out_len);
			res = crypt();
		}

		if (res != CRYPT_OK)
		{
			return false;
		}

		out_data.resize(out_len);
		data = std::move(out_data);
		return true;
	}

	std::string rsa::encrypt(const std::string& data, const std::string& hash, const std::string& key)
	{
		rsa_key new_key;
		rsa_import(cs(key.data()), ul(key.size()), &new_key);

		const auto _ = gsl::finally([&]()
		{
			rsa_free(&new_key);
		});

		std::string out_data{};
		out_data.resize(std::max(ul(data.size() * 3), ul(0x100)));

		unsigned long out_len = ul(out_data.size());

		ltc_rsa_op_parameters params{};
		std::memset(&params, 0, sizeof(params));

		// --- core config ---
		params.padding = LTC_PKCS_1_OAEP;
		params.wprng = prng_.get_id();
		params.prng = prng_.get_state();

		params.params.hash_idx = find_hash(hash.c_str());

		// optional OAEP label (equivalent to old lparam)
		params.u.crypt.lparam = nullptr;
		params.u.crypt.lparamlen = 0;

		auto crypt = [&]() -> int
		{
			return rsa_encrypt_key_v2(
				cs(data.data()),
				ul(data.size()),
				cs(out_data.data()),
				&out_len,
				&params,
				&new_key
			);
		};

		int res = crypt();

		if (res == CRYPT_BUFFER_OVERFLOW)
		{
			out_data.resize(out_len);
			res = crypt();
		}

		if (res == CRYPT_OK)
		{
			out_data.resize(out_len);
			return out_data;
		}

		return {};
	}

	std::string rsa::decrypt(const std::string& data, const std::string& hash, const std::string& key)
	{
		rsa_key new_key;
		if (rsa_import(cs(key.data()), ul(key.size()), &new_key) != CRYPT_OK)
		{
			return {};
		}

		const auto _ = gsl::finally([&]()
		{
			rsa_free(&new_key);
		});

		std::string out_data{};
		out_data.resize(data.size());
		unsigned long out_len = ul(out_data.size());

		ltc_rsa_op_parameters params{};
		params.padding = LTC_PKCS_1_OAEP;
		params.params.hash_idx = find_hash(hash.c_str());
		params.params.mgf1_hash_idx = params.params.hash_idx;

		auto status = 0;
		if (rsa_decrypt_key_v2(cs(data.data()), ul(data.size()), cs(out_data.data()), &out_len, &params, &status, &new_key) != CRYPT_OK || !status)
		{
			return {};
		}

		out_data.resize(out_len);
		return out_data;
	}

	std::string des3::encrypt(const std::string& data, const std::string& iv, const std::string& key)
	{
		std::string enc_data;
		enc_data.resize(data.size());

		symmetric_CBC cbc;
		const auto des3 = find_cipher("3des");

		cbc_start(des3, cs(iv.data()), cs(key.data()), static_cast<int>(key.size()), 0, &cbc);
		cbc_encrypt(cs(data.data()), cs(enc_data.data()), ul(data.size()), &cbc);
		cbc_done(&cbc);

		return enc_data;
	}

	std::string des3::decrypt(const std::string& data, const std::string& iv, const std::string& key)
	{
		std::string dec_data;
		dec_data.resize(data.size());

		symmetric_CBC cbc;
		const auto des3 = find_cipher("3des");

		cbc_start(des3, cs(iv.data()), cs(key.data()), static_cast<int>(key.size()), 0, &cbc);
		cbc_decrypt(cs(data.data()), cs(dec_data.data()), ul(data.size()), &cbc);
		cbc_done(&cbc);

		return dec_data;
	}

	std::string tiger::compute(const std::string& data, const bool hex)
	{
		return compute(cs(data.data()), data.size(), hex);
	}

	std::string tiger::compute(const uint8_t* data, const size_t length, const bool hex)
	{
		uint8_t buffer[24] = {0};

		hash_state state;
		tiger_init(&state);
		size_t offset = 0;
		while (offset < length)
		{
			const auto chunk = static_cast<unsigned long>(std::min<size_t>(length - offset, 0x40000000u));
			tiger_process(&state, data + offset, chunk);
			offset += chunk;
		}
		tiger_done(&state, buffer);

		std::string hash(cs(buffer), sizeof(buffer));
		if (!hex) return hash;

		return string::dump_hex(hash, "");
	}

	std::string aes::encrypt(const std::string& data, const std::string& iv, const std::string& key)
	{
		std::string enc_data;
		enc_data.resize(data.size());

		symmetric_CBC cbc;
		const auto aes = find_cipher("aes");

		cbc_start(aes, cs(iv.data()), cs(key.data()),
		          static_cast<int>(key.size()), 0, &cbc);
		cbc_encrypt(cs(data.data()),
		            cs(enc_data.data()),
		            ul(data.size()), &cbc);
		cbc_done(&cbc);

		return enc_data;
	}

	std::string aes::decrypt(const std::string& data, const std::string& iv, const std::string& key)
	{
		std::string dec_data;
		dec_data.resize(data.size());

		symmetric_CBC cbc;
		const auto aes = find_cipher("aes");

		cbc_start(aes, cs(iv.data()), cs(key.data()),
		          static_cast<int>(key.size()), 0, &cbc);
		cbc_decrypt(cs(data.data()),
		            cs(dec_data.data()),
		            ul(data.size()), &cbc);
		cbc_done(&cbc);

		return dec_data;
	}

	std::string aes::crypt_ctr_little_endian(const std::string_view data, const std::string_view iv, const std::string_view key)
	{
		std::string result;
		result.resize(data.size());

		symmetric_CTR ctr;
		ctr_start(find_cipher("aes"), cs(iv.data()), cs(key.data()), static_cast<int>(key.size()), 0, CTR_COUNTER_LITTLE_ENDIAN, &ctr);
		ctr_decrypt(cs(data.data()), cs(result.data()), ul(data.size()), &ctr);
		ctr_done(&ctr);

		return result;
	}

	std::string hmac_sha1::compute(const std::string& data, const std::string& key)
	{
		std::string buffer;
		buffer.resize(20);

		hmac_state state;
		hmac_init(&state, find_hash("sha1"), cs(key.data()), ul(key.size()));
		hmac_process(&state, cs(data.data()), static_cast<int>(data.size()));

		auto out_len = ul(buffer.size());
		hmac_done(&state, cs(buffer.data()), &out_len);

		buffer.resize(out_len);
		return buffer;
	}

	std::string sha1::compute(const std::string& data, const bool hex)
	{
		return compute(cs(data.data()), data.size(), hex);
	}

	std::string sha1::compute(const uint8_t* data, const size_t length, const bool hex)
	{
		uint8_t buffer[20] = {0};

		hash_state state;
		sha1_init(&state);
		size_t offset = 0;
		while (offset < length)
		{
			const auto chunk = static_cast<unsigned long>(std::min<size_t>(length - offset, 0x40000000u));
			sha1_process(&state, data + offset, chunk);
			offset += chunk;
		}
		sha1_done(&state, buffer);

		std::string hash(cs(buffer), sizeof(buffer));
		if (!hex) return hash;

		return string::dump_hex(hash, "");
	}

	namespace
	{
		bool has_sha_ni() noexcept
		{
			static const bool supported = []() noexcept
			{
				int regs[4]{};
				__cpuid(regs, 0);
				if (regs[0] < 7)
				{
					return false;
				}
				__cpuid(regs, 1);
				const bool ssse3 = (regs[2] & (1 << 9)) != 0;
				const bool sse41 = (regs[2] & (1 << 19)) != 0;
				__cpuidex(regs, 7, 0);
				const bool sha = (regs[1] & (1 << 29)) != 0;
				return ssse3 && sse41 && sha;
			}();
			return supported;
		}

		void sha256_shani_transform(uint32_t state[8], const uint8_t* data, size_t blocks) noexcept
		{
			alignas(16) static constexpr uint32_t k[64] = {
				0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u,
				0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
				0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
				0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
				0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu,
				0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
				0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u,
				0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
				0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
				0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
				0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u,
				0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
				0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u,
				0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
				0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
				0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u,
			};

			__m128i tmp = _mm_loadu_si128(reinterpret_cast<const __m128i*>(state));
			__m128i state1 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(state + 4));
			tmp = _mm_shuffle_epi32(tmp, 0xB1);
			state1 = _mm_shuffle_epi32(state1, 0x1B);
			__m128i state0 = _mm_alignr_epi8(tmp, state1, 8);
			state1 = _mm_blend_epi16(state1, tmp, 0xF0);

			const __m128i shuf_mask = _mm_set_epi64x(0x0c0d0e0f08090a0bll, 0x0405060700010203ll);

			const auto round4 = [&](const __m128i msg_vec, const uint32_t* kc) noexcept
			{
				__m128i msg = _mm_add_epi32(msg_vec, _mm_load_si128(reinterpret_cast<const __m128i*>(kc)));
				state1 = _mm_sha256rnds2_epu32(state1, state0, msg);
				msg = _mm_shuffle_epi32(msg, 0x0E);
				state0 = _mm_sha256rnds2_epu32(state0, state1, msg);
			};

			const auto next_msg = [](__m128i m0, __m128i m2, __m128i m3) noexcept
			{
				const __m128i t = _mm_alignr_epi8(m3, m2, 4);
				m0 = _mm_add_epi32(m0, t);
				return _mm_sha256msg2_epu32(m0, m3);
			};

			while (blocks > 0)
			{
				const __m128i abef_save = state0;
				const __m128i cdgh_save = state1;

				__m128i msg0 = _mm_shuffle_epi8(_mm_loadu_si128(reinterpret_cast<const __m128i*>(data + 0)), shuf_mask);
				round4(msg0, k + 0);

				__m128i msg1 = _mm_shuffle_epi8(_mm_loadu_si128(reinterpret_cast<const __m128i*>(data + 16)), shuf_mask);
				round4(msg1, k + 4);
				msg0 = _mm_sha256msg1_epu32(msg0, msg1);

				__m128i msg2 = _mm_shuffle_epi8(_mm_loadu_si128(reinterpret_cast<const __m128i*>(data + 32)), shuf_mask);
				round4(msg2, k + 8);
				msg1 = _mm_sha256msg1_epu32(msg1, msg2);

				__m128i msg3 = _mm_shuffle_epi8(_mm_loadu_si128(reinterpret_cast<const __m128i*>(data + 48)), shuf_mask);
				round4(msg3, k + 12);
				msg0 = next_msg(msg0, msg2, msg3);
				msg2 = _mm_sha256msg1_epu32(msg2, msg3);

				round4(msg0, k + 16);
				msg1 = next_msg(msg1, msg3, msg0);
				msg3 = _mm_sha256msg1_epu32(msg3, msg0);

				round4(msg1, k + 20);
				msg2 = next_msg(msg2, msg0, msg1);
				msg0 = _mm_sha256msg1_epu32(msg0, msg1);

				round4(msg2, k + 24);
				msg3 = next_msg(msg3, msg1, msg2);
				msg1 = _mm_sha256msg1_epu32(msg1, msg2);

				round4(msg3, k + 28);
				msg0 = next_msg(msg0, msg2, msg3);
				msg2 = _mm_sha256msg1_epu32(msg2, msg3);

				round4(msg0, k + 32);
				msg1 = next_msg(msg1, msg3, msg0);
				msg3 = _mm_sha256msg1_epu32(msg3, msg0);

				round4(msg1, k + 36);
				msg2 = next_msg(msg2, msg0, msg1);
				msg0 = _mm_sha256msg1_epu32(msg0, msg1);

				round4(msg2, k + 40);
				msg3 = next_msg(msg3, msg1, msg2);
				msg1 = _mm_sha256msg1_epu32(msg1, msg2);

				round4(msg3, k + 44);
				msg0 = next_msg(msg0, msg2, msg3);
				msg2 = _mm_sha256msg1_epu32(msg2, msg3);

				round4(msg0, k + 48);
				msg1 = next_msg(msg1, msg3, msg0);
				msg3 = _mm_sha256msg1_epu32(msg3, msg0);

				round4(msg1, k + 52);
				msg2 = next_msg(msg2, msg0, msg1);

				round4(msg2, k + 56);
				msg3 = next_msg(msg3, msg1, msg2);

				round4(msg3, k + 60);

				state0 = _mm_add_epi32(state0, abef_save);
				state1 = _mm_add_epi32(state1, cdgh_save);

				data += 64;
				blocks--;
			}

			tmp = _mm_shuffle_epi32(state0, 0x1B);
			state1 = _mm_shuffle_epi32(state1, 0xB1);
			state0 = _mm_blend_epi16(tmp, state1, 0xF0);
			state1 = _mm_alignr_epi8(state1, tmp, 8);
			_mm_storeu_si128(reinterpret_cast<__m128i*>(state), state0);
			_mm_storeu_si128(reinterpret_cast<__m128i*>(state + 4), state1);
		}
	}

	sha256::stream::stream()
		: use_shani_(has_sha_ni())
	{
		if (this->use_shani_)
		{
			this->state_[0] = 0x6a09e667u;
			this->state_[1] = 0xbb67ae85u;
			this->state_[2] = 0x3c6ef372u;
			this->state_[3] = 0xa54ff53au;
			this->state_[4] = 0x510e527fu;
			this->state_[5] = 0x9b05688cu;
			this->state_[6] = 0x1f83d9abu;
			this->state_[7] = 0x5be0cd19u;
		}
		else
		{
			sha256_init(&this->ltc_state_);
		}
	}

	void sha256::stream::update(const void* data, size_t length)
	{
		if (!data || length == 0)
		{
			return;
		}

		const auto* ptr = static_cast<const uint8_t*>(data);
		if (!this->use_shani_)
		{
			while (length > 0)
			{
				const auto chunk = static_cast<unsigned long>(std::min<size_t>(length, 0x40000000u));
				sha256_process(&this->ltc_state_, ptr, chunk);
				ptr += chunk;
				length -= chunk;
			}
			return;
		}

		this->total_bytes_ += length;

		if (this->block_len_ > 0)
		{
			const auto take = std::min<size_t>(64 - this->block_len_, length);
			std::memcpy(this->block_ + this->block_len_, ptr, take);
			this->block_len_ += take;
			ptr += take;
			length -= take;

			if (this->block_len_ == 64)
			{
				sha256_shani_transform(this->state_, this->block_, 1);
				this->block_len_ = 0;
			}
		}

		if (length >= 64)
		{
			const auto blocks = length / 64;
			sha256_shani_transform(this->state_, ptr, blocks);
			const auto consumed = blocks * 64;
			ptr += consumed;
			length -= consumed;
		}

		if (length > 0)
		{
			std::memcpy(this->block_, ptr, length);
			this->block_len_ = length;
		}
	}

	void sha256::stream::finish(uint8_t out[32])
	{
		if (!this->use_shani_)
		{
			sha256_done(&this->ltc_state_, out);
			return;
		}

		this->block_[this->block_len_++] = 0x80;
		if (this->block_len_ > 56)
		{
			std::memset(this->block_ + this->block_len_, 0, 64 - this->block_len_);
			sha256_shani_transform(this->state_, this->block_, 1);
			this->block_len_ = 0;
		}

		std::memset(this->block_ + this->block_len_, 0, 56 - this->block_len_);
		const uint64_t total_bits = this->total_bytes_ * 8;
		for (int i = 0; i < 8; i++)
		{
			this->block_[56 + i] = static_cast<uint8_t>(total_bits >> ((7 - i) * 8));
		}
		sha256_shani_transform(this->state_, this->block_, 1);

		for (int i = 0; i < 8; i++)
		{
			const uint32_t v = _byteswap_ulong(this->state_[i]);
			std::memcpy(out + i * 4, &v, 4);
		}
	}

	std::string sha256::stream::finish(const bool hex)
	{
		uint8_t buffer[32]{};
		this->finish(buffer);
		std::string hash(cs(buffer), sizeof(buffer));
		if (!hex) return hash;
		return string::dump_hex(hash, "");
	}

	std::string sha256::compute(const std::string& data, const bool hex)
	{
		return compute(cs(data.data()), data.size(), hex);
	}

	std::string sha256::compute(const uint8_t* data, const size_t length, const bool hex)
	{
		stream s;
		s.update(data, length);
		return s.finish(hex);
	}

	std::string sha512::compute(const std::string& data, const bool hex)
	{
		return compute(cs(data.data()), data.size(), hex);
	}

	std::string sha512::compute(const uint8_t* data, const size_t length, const bool hex)
	{
		uint8_t buffer[64] = {0};

		hash_state state;
		sha512_init(&state);
		size_t offset = 0;
		while (offset < length)
		{
			const auto chunk = static_cast<unsigned long>(std::min<size_t>(length - offset, 0x40000000u));
			sha512_process(&state, data + offset, chunk);
			offset += chunk;
		}
		sha512_done(&state, buffer);

		std::string hash(cs(buffer), sizeof(buffer));
		if (!hex) return hash;

		return string::dump_hex(hash, "");
	}

	std::uint32_t crc32::compute(const uint8_t* data, const size_t length)
	{
		if (data == nullptr)
		{
			return 0;
		}

		unsigned long crc = ::crc32(0L, Z_NULL, 0);
		crc = ::crc32(crc, reinterpret_cast<const unsigned char*>(data), static_cast<std::uint32_t>(length));
		return crc;
	}

	std::string base64::encode(const uint8_t* data, const size_t len)
	{
		std::string result;
		result.resize((len + 2) * 2);

		auto out_len = ul(result.size());
		if (base64_encode(data, ul(len), result.data(), &out_len) != CRYPT_OK)
		{
			return {};
		}

		result.resize(out_len);
		return result;
	}

	std::string base64::encode(const std::string& data)
	{
		return base64::encode(cs(data.data()), static_cast<unsigned>(data.size()));
	}

	std::string base64::decode(const std::string& data)
	{
		std::string result;
		result.resize((data.size() + 2) * 2);

		auto out_len = ul(result.size());
		if (base64_decode(data.data(), ul(data.size()), cs(result.data()), &out_len) != CRYPT_OK)
		{
			return {};
		}

		result.resize(out_len);
		return result;
	}

	unsigned int jenkins_one_at_a_time::compute(const std::string& data)
	{
		return compute(data.data(), data.size());
	}

	unsigned int jenkins_one_at_a_time::compute(const char* key, const size_t len)
	{
		unsigned int hash, i;
		for (hash = i = 0; i < len; ++i)
		{
			hash += key[i];
			hash += (hash << 10);
			hash ^= (hash >> 6);
		}
		hash += (hash << 3);
		hash ^= (hash >> 11);
		hash += (hash << 15);
		return hash;
	}

	uint32_t random::get_integer()
	{
		uint32_t result;
		random::get_data(&result, sizeof(result));
		return result;
	}

	std::string random::get_challenge()
	{
		std::string result;
		result.resize(sizeof(uint32_t));
		random::get_data(result.data(), result.size());
		return string::dump_hex(result, "");
	}

	void random::get_data(void* data, const size_t size)
	{
		prng_.read(data, size);
	}
}

#include <std_include.hpp>
#include "material.hpp"
#include "sound.hpp"
#include "sound_mix.hpp"
#include "weapon_anim.hpp"
#include "xmodel.hpp"

#include <t9/zone/loader.hpp>

#include <DirectXPackedVector.h>

namespace zonetool::t9::converter::t7::weapon_anim
{
	namespace
	{
		namespace target = zonetool::t7;

		std::set<std::string> unusable_anims;

		constexpr auto tolerance = 0.0005f; // step of a half between 0.5 and 1

		DirectX::XMVECTOR load(const DirectX::XMFLOAT4& value)
		{
			return DirectX::XMLoadFloat4(&value);
		}

		DirectX::XMVECTOR load(const DirectX::XMFLOAT3& value)
		{
			return DirectX::XMLoadFloat3(&value);
		}

		bone_pose combine(const bone_pose& parent, const bone_pose& local)
		{
			bone_pose world{};
			DirectX::XMStoreFloat4(&world.rotation, DirectX::XMQuaternionMultiply(load(local.rotation), load(parent.rotation)));
			DirectX::XMStoreFloat3(&world.position, DirectX::XMVectorAdd(load(parent.position), DirectX::XMVector3Rotate(load(local.position), load(parent.rotation))));
			return world;
		}

		bone_pose get_local(const bone_pose& parent, const bone_pose& world)
		{
			bone_pose local{};
			const auto inverse = DirectX::XMQuaternionConjugate(load(parent.rotation));
			DirectX::XMStoreFloat4(&local.rotation, DirectX::XMQuaternionNormalize(DirectX::XMQuaternionMultiply(load(world.rotation), inverse)));
			DirectX::XMStoreFloat3(&local.position, DirectX::XMVector3Rotate(DirectX::XMVectorSubtract(load(world.position), load(parent.position)), inverse));
			return local;
		}

		DirectX::XMFLOAT4 mix(const DirectX::XMFLOAT4& from, const DirectX::XMFLOAT4& to, const float fraction)
		{
			DirectX::XMFLOAT4 result{};
			DirectX::XMStoreFloat4(&result, DirectX::XMQuaternionSlerp(load(from), load(to), fraction));
			return result;
		}

		DirectX::XMFLOAT3 mix(const DirectX::XMFLOAT3& from, const DirectX::XMFLOAT3& to, const float fraction)
		{
			DirectX::XMFLOAT3 result{};
			DirectX::XMStoreFloat3(&result, DirectX::XMVectorLerp(load(from), load(to), fraction));
			return result;
		}

		DirectX::XMFLOAT4 to_float(const xanim::quaternion& value)
		{
			return {value[0], value[1], value[2], value[3]};
		}

		DirectX::XMFLOAT3 to_float(const xanim::vector& value)
		{
			return {value[0], value[1], value[2]};
		}

		template <typename T>
		auto sample(const std::vector<T>& keys, const float frame)
		{
			const auto next = std::ranges::find_if(keys, [&](const T& key) { return key.frame >= frame; });
			if (next == keys.end() || next == keys.begin())
			{
				return to_float(next == keys.end() ? keys.back().value : next->value);
			}

			const auto& previous = *std::prev(next);
			return mix(to_float(previous.value), to_float(next->value), (frame - previous.frame) / (next->frame - previous.frame));
		}

		bone_pose sample_track(const xanim::bone_track& track, const bone_pose& rest, const float frame)
		{
			auto pose = rest;
			pose.rotation = track.rotation.empty() ? rest.rotation : sample(track.rotation, frame);
			if (!track.translation.empty())
			{
				DirectX::XMStoreFloat3(&pose.position, DirectX::XMVectorAdd(load(rest.position), load(sample(track.translation, frame))));
			}

			return pose;
		}

		rig make_rig(const XSkeleton* skeleton)
		{
			rig result;
			const auto get_world = [&](const std::uint32_t bone)
			{
				const auto& rest = skeleton->baseMat[bone];
				return bone_pose{{rest.quat[0], rest.quat[1], rest.quat[2], rest.quat[3]}, {rest.trans[0], rest.trans[1], rest.trans[2]}};
			};

			for (auto i = 0u; i < xmodel::count_bones(skeleton); i++)
			{
				const auto parent = xmodel::get_parent(skeleton, i);
				result.add({xanim::get_bone_name(static_cast<scr_string_t>(skeleton->boneNames[i])), parent, parent ? get_local(get_world(*parent), get_world(i)) : get_world(i)});
			}

			return result;
		}

		rig make_rig(const target::XModel* model)
		{
			rig result;
			const auto get_world = [&](const std::uint32_t bone)
			{
				const auto& rest = model->baseMat[bone];
				return bone_pose{{rest.quat[0], rest.quat[1], rest.quat[2], rest.quat[3]}, {rest.trans[0], rest.trans[1], rest.trans[2]}};
			};

			for (std::uint32_t i = 0; i < model->numBones; i++)
			{
				const auto parent = i < model->numRootBones ? std::nullopt : std::optional<std::uint32_t>(i - model->parentList[i - model->numRootBones]);
				result.add({zonetool::SL_ConvertToString(model->boneNames[i]), parent, parent ? get_local(get_world(*parent), get_world(i)) : get_world(i)});
			}

			return result;
		}

		bool is_finger(const std::string& name)
		{
			return std::ranges::any_of(std::array{"j_index", "j_mid", "j_ring", "j_pinky", "j_thumb"}, [&](const char* prefix) { return name.starts_with(prefix); });
		}

		bool is_palm_bone(const std::string& name) // other axes in the two games
		{
			return name.starts_with("j_indexbase_") || name.starts_with("j_ringbase_") || name.starts_with("j_pinkybase_");
		}

		bool is_aim_tag(const std::string_view name) // only the one-bone aim, jump and walk anims of BO3 move them, a full anim halves the aim
		{
			return name == "tag_torso" || name == "tag_view" || name == "tag_ads" || name == "tag_cambone";
		}

		class retargeter
		{
		public:
			explicit retargeter(const view_rigs& rigs)
				: rigs_(rigs), source_rest_(rigs.source.get_world(rigs.source.get_rest())), target_rest_(rigs.target.get_world(rigs.target.get_rest()))
			{
				for (const auto& bone : rigs.target.bones())
				{
					this->sources_.push_back(rigs.source.find(bone.name));
				}
			}

			std::vector<bone_pose> convert(const std::vector<bone_pose>& source) const // world poses of T9 to local poses of BO3
			{
				const auto& bones = this->rigs_.target.bones();
				std::vector<bone_pose> world(bones.size());
				std::vector<bone_pose> local(bones.size());
				for (auto i = 0u; i < bones.size(); i++)
				{
					const auto& bone = bones[i];
					const auto parent = bone.parent ? world[*bone.parent] : bone_pose{};
					local[i] = bone.rest;
					if (this->sources_[i])
					{
						auto wanted = source[*this->sources_[i]];
						if (is_palm_bone(bone.name) && bone.parent && this->sources_[*bone.parent])
						{
							wanted.rotation = this->turn_palm_bone(i, source);
						}

						local[i] = get_local(parent, wanted);
						if (is_aim_tag(bone.name) && bone.parent && this->sources_[*bone.parent]) // its track is left out, its bones take the motion
						{
							local[i] = get_local(this->source_rest_[*this->sources_[*bone.parent]], this->source_rest_[*this->sources_[i]]);
						}

						if (is_finger(bone.name))
						{
							local[i].position = bone.rest.position; // the BO3 hand keeps its bone lengths
						}
					}

					world[i] = combine(parent, local[i]);
				}

				return local;
			}

		private:
			const view_rigs& rigs_;
			std::vector<bone_pose> source_rest_;
			std::vector<bone_pose> target_rest_;
			std::vector<std::optional<std::uint32_t>> sources_;

			DirectX::XMFLOAT4 turn_palm_bone(const std::uint32_t bone, const std::vector<bone_pose>& source) const
			{
				const auto source_bone = *this->sources_[bone];
				const auto wrist = *this->rigs_.target.bones()[bone].parent;
				const auto source_wrist = *this->sources_[wrist];
				const auto rest = load(get_local(this->source_rest_[source_wrist], this->source_rest_[source_bone]).rotation);
				const auto posed = load(get_local(source[source_wrist], source[source_bone]).rotation);
				const auto target_rest = load(get_local(this->target_rest_[wrist], this->target_rest_[bone]).rotation);
				const auto turn = DirectX::XMQuaternionMultiply(DirectX::XMQuaternionConjugate(rest), posed);
				DirectX::XMFLOAT4 result{};
				DirectX::XMStoreFloat4(&result, DirectX::XMQuaternionMultiply(DirectX::XMQuaternionMultiply(target_rest, turn), load(source[source_wrist].rotation)));
				return result;
			}
		};

		class track_reader
		{
		public:
			track_reader(const XAnim* asset, const view_rigs& rigs)
				: asset_(asset), rigs_(rigs), tracks_(xanim::read_tracks(asset)), frame_count_(std::min(static_cast<std::uint32_t>(asset->numframes), 0xFFu) + 1)
			{
				for (auto i = 0u; i < asset->boneNameCount; i++)
				{
					this->bones_.emplace(xanim::get_bone_name(static_cast<scr_string_t>(asset->boneNames[i])), i);
				}
			}

			std::vector<target_track> read() const
			{
				std::vector<target_track> result;
				if (this->bones_.contains("j_shoulder_ri"))
				{
					result = this->read_arms();
				}
				else
				{
					this->add_tags(result);
				}

				for (const auto& [name, bone] : this->bones_)
				{
					if (this->rigs_.gun_bones.contains(name) && !this->rigs_.target.find(name))
					{
						result.push_back(this->sample_bone(name, bone, {}));
					}
				}

				if (result.size() > 1)
				{
					std::erase_if(result, [](const target_track& track) { return is_aim_tag(track.name); });
				}

				return result;
			}

		private:
			const XAnim* asset_;
			const view_rigs& rigs_;
			std::vector<xanim::bone_track> tracks_;
			std::uint32_t frame_count_;
			std::map<std::string, std::uint32_t> bones_;

			target_track sample_bone(const std::string& name, const std::uint32_t bone, const bone_pose& rest) const
			{
				target_track track{name};
				for (auto frame = 0u; frame < this->frame_count_; frame++)
				{
					track.poses.push_back(sample_track(this->tracks_[bone], rest, static_cast<float>(frame)));
				}

				return track;
			}

			void add_tags(std::vector<target_track>& result) const
			{
				for (const auto& [name, bone] : this->bones_)
				{
					const auto source = this->rigs_.source.find(name);
					if (source && name.starts_with("tag_") && this->rigs_.target.find(name))
					{
						result.push_back(this->sample_bone(name, bone, this->rigs_.source.bones()[*source].rest));
					}
				}
			}

			std::vector<target_track> read_arms() const
			{
				std::vector<target_track> result;
				for (const auto& bone : this->rigs_.target.bones())
				{
					result.push_back({bone.name});
				}

				const retargeter retarget(this->rigs_);
				const auto& source = this->rigs_.source.bones();
				for (auto frame = 0u; frame < this->frame_count_; frame++)
				{
					auto local = this->rigs_.source.get_rest();
					for (auto i = 0u; i < source.size(); i++)
					{
						if (const auto found = this->bones_.find(source[i].name); found != this->bones_.end())
						{
							local[i] = sample_track(this->tracks_[found->second], source[i].rest, static_cast<float>(frame));
						}
					}

					const auto converted = retarget.convert(this->rigs_.source.get_world(local));
					for (auto i = 0u; i < converted.size(); i++)
					{
						result[i].poses.push_back(converted[i]);
					}
				}

				return result;
			}
		};

		float get_difference(const DirectX::XMFLOAT4& a, const DirectX::XMFLOAT4& b)
		{
			const auto sign = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0.0f ? -1.0f : 1.0f;
			return std::max({std::abs(a.x - sign * b.x), std::abs(a.y - sign * b.y), std::abs(a.z - sign * b.z), std::abs(a.w - sign * b.w)});
		}

		float get_difference(const DirectX::XMFLOAT3& a, const DirectX::XMFLOAT3& b)
		{
			return std::max({std::abs(a.x - b.x), std::abs(a.y - b.y), std::abs(a.z - b.z)});
		}

		template <typename T>
		std::vector<std::uint8_t> find_keys(const std::vector<bone_pose>& poses, T bone_pose::* field) // the frames that the game cannot interpolate
		{
			std::vector<std::uint8_t> keys{0};
			const auto last = static_cast<std::uint32_t>(poses.size() - 1);
			for (auto start = 0u; start < last;)
			{
				auto end = start + 1;
				const auto fits = [&](const std::uint32_t candidate)
				{
					for (auto i = start + 1; i < candidate; i++)
					{
						const auto fraction = static_cast<float>(i - start) / static_cast<float>(candidate - start);
						if (get_difference(mix(poses[start].*field, poses[candidate].*field, fraction), poses[i].*field) > tolerance)
						{
							return false;
						}
					}

					return true;
				};

				while (end < last && fits(end + 1))
				{
					end++;
				}

				keys.push_back(static_cast<std::uint8_t>(end));
				start = end;
			}

			return keys;
		}

		template <typename T>
		bool is_fixed(const std::vector<bone_pose>& poses, T bone_pose::* field)
		{
			return std::ranges::all_of(poses, [&](const bone_pose& pose) { return get_difference(pose.*field, poses.front().*field) <= tolerance; });
		}

		rotation_kind get_rotation_kind(const target_track& track)
		{
			if (!is_fixed(track.poses, &bone_pose::rotation))
			{
				return rotation_kind::moving;
			}

			return get_difference(track.poses.front().rotation, {0.0f, 0.0f, 0.0f, 1.0f}) <= tolerance ? rotation_kind::none : rotation_kind::fixed;
		}

		class track_writer
		{
		public:
			explicit track_writer(std::vector<target_track> tracks)
				: tracks_(std::move(tracks))
			{
				std::ranges::stable_sort(this->tracks_, {}, get_rotation_kind);
				for (const auto& track : this->tracks_)
				{
					this->write_rotation(track);
				}

				for (auto i = 0u; i < this->tracks_.size(); i++)
				{
					this->write_moving_translation(i);
				}

				for (const auto kind : {target::StaticTranslatedBoneCount, target::NoneTranslatedBoneCount})
				{
					for (auto i = 0u; i < this->tracks_.size(); i++)
					{
						this->write_fixed_translation(i, kind);
					}
				}
			}

			void store(target::XAnimParts& converted, utils::memory::allocator& allocator) const
			{
				const auto store = [&](const auto& values, auto*& data, std::uint32_t& count)
				{
					count = static_cast<std::uint32_t>(values.size());
					data = values.empty() ? nullptr : allocator.allocate_array<std::remove_reference_t<decltype(*data)>>(values.size());
					std::ranges::copy(values, data);
				};

				converted.numBones = static_cast<std::uint16_t>(this->tracks_.size());
				std::ranges::copy(this->counts_, converted.boneCount);
				converted.boneCount[target::TotalBoneCount] = converted.numBones;
				converted.names = allocator.allocate_array<target::ScrString_t>(this->tracks_.size());
				for (auto i = 0u; i < this->tracks_.size(); i++)
				{
					converted.names[i] = zonetool::SL_GetString(this->tracks_[i].name.data());
				}

				store(this->bytes_, converted.dataByte, converted.dataByteCount);
				store(this->shorts_, converted.dataShort, converted.dataShortCount);
				store(this->ints_, converted.dataInt, converted.dataIntCount);
				store(this->frame_shorts_, converted.randomDataShort, converted.randomDataShortCount);
			}

		private:
			std::vector<target_track> tracks_;
			std::array<std::uint32_t, target::TotalBoneCount> counts_{};
			std::vector<std::uint8_t> bytes_;
			std::vector<std::int16_t> shorts_;
			std::vector<std::int32_t> ints_;
			std::vector<std::int16_t> frame_shorts_;

			static void append_rotation(std::vector<std::int16_t>& out, const DirectX::XMFLOAT4& value)
			{
				for (const auto component : {value.x, value.y, value.z, value.w})
				{
					out.push_back(static_cast<std::int16_t>(DirectX::PackedVector::XMConvertFloatToHalf(component)));
				}
			}

			void append_vector(const DirectX::XMFLOAT3& value)
			{
				for (const auto component : {value.x, value.y, value.z})
				{
					this->ints_.push_back(std::bit_cast<std::int32_t>(component));
				}
			}

			void append_keys(const std::vector<std::uint8_t>& keys)
			{
				this->shorts_.push_back(static_cast<std::int16_t>(keys.size() - 1));
				this->bytes_.insert(this->bytes_.end(), keys.begin(), keys.end());
			}

			void write_rotation(const target_track& track)
			{
				const auto kind = get_rotation_kind(track);
				if (kind == rotation_kind::none)
				{
					this->counts_[target::NoneRotatedBoneCount]++;
				}
				else if (kind == rotation_kind::fixed)
				{
					this->counts_[target::NormalStaticRotatedBoneCount]++;
					append_rotation(this->shorts_, track.poses.front().rotation);
				}
				else
				{
					this->counts_[target::NormalRotatedBoneCount]++;
					const auto keys = find_keys(track.poses, &bone_pose::rotation);
					this->append_keys(keys);
					auto previous = track.poses.front().rotation;
					for (const auto key : keys)
					{
						auto value = track.poses[key].rotation;
						if (DirectX::XMVectorGetX(DirectX::XMQuaternionDot(load(value), load(previous))) < 0.0f)
						{
							value = {-value.x, -value.y, -value.z, -value.w};
						}

						append_rotation(this->frame_shorts_, value);
						previous = value;
					}
				}
			}

			void write_moving_translation(const std::uint32_t bone)
			{
				const auto& poses = this->tracks_[bone].poses;
				if (is_fixed(poses, &bone_pose::position))
				{
					return;
				}

				auto mins = load(poses.front().position);
				auto maxs = mins;
				for (const auto& pose : poses)
				{
					mins = DirectX::XMVectorMin(mins, load(pose.position));
					maxs = DirectX::XMVectorMax(maxs, load(pose.position));
				}

				const auto step = DirectX::XMVectorScale(DirectX::XMVectorSubtract(maxs, mins), 1.0f / 65535.0f);
				DirectX::XMFLOAT3 origin{};
				DirectX::XMFLOAT3 scale{};
				DirectX::XMStoreFloat3(&origin, mins);
				DirectX::XMStoreFloat3(&scale, step);
				const auto keys = find_keys(poses, &bone_pose::position);
				this->counts_[target::PreciseTranslatedBoneCount]++;
				this->bytes_.push_back(static_cast<std::uint8_t>(bone));
				this->append_keys(keys);
				this->append_vector(origin);
				this->append_vector(scale);
				const auto pack = [](const float value, const float first, const float size)
				{
					return static_cast<std::int16_t>(size > 0.0f ? std::clamp(std::lround((value - first) / size), 0l, 65535l) : 0l);
				};

				for (const auto key : keys)
				{
					const auto& position = poses[key].position;
					this->frame_shorts_.push_back(pack(position.x, origin.x, scale.x));
					this->frame_shorts_.push_back(pack(position.y, origin.y, scale.y));
					this->frame_shorts_.push_back(pack(position.z, origin.z, scale.z));
				}
			}

			void write_fixed_translation(const std::uint32_t bone, const target::BoneCountTypes wanted)
			{
				const auto& poses = this->tracks_[bone].poses;
				if (!is_fixed(poses, &bone_pose::position))
				{
					return;
				}

				const auto& position = poses.front().position;
				const auto kind = get_difference(position, {}) <= tolerance ? target::NoneTranslatedBoneCount : target::StaticTranslatedBoneCount;
				if (kind != wanted)
				{
					return;
				}

				this->counts_[kind]++;
				this->bytes_.push_back(static_cast<std::uint8_t>(bone));
				if (kind == target::StaticTranslatedBoneCount)
				{
					this->append_vector(position);
				}
			}
		};

		void convert_notifies(const XAnim* asset, target::XAnimParts& converted, utils::memory::allocator& allocator)
		{
			std::vector<target::XAnimNotifyInfo> notifies;
			const auto empty = zonetool::SL_GetString("");
			for (auto i = 0u; asset->notifies && i < asset->notifyCount; i++)
			{
				const auto& notify = asset->notifies[i];
				const auto* rumble = material::find_stock_asset<target::RumbleInfo>(target::ASSET_TYPE_RUMBLE, notify.sound);
				const auto name = notify.sound.value && !rumble ? sound::add_alias(notify.sound, false, xhash_name(asset->name)) : std::string{};
				if (rumble || !name.empty())
				{
					notifies.push_back({zonetool::SL_GetString(rumble ? "rumble" : "sound"), notify.time, zonetool::SL_GetString(rumble ? rumble->name : name.data()), empty});
				}
			}

			notifies.push_back({zonetool::SL_GetString("self notify"), 1.0f, zonetool::SL_GetString("end"), empty}); // TODO: the other notify names, T9 encrypts them
			converted.notifyCount = static_cast<std::uint8_t>(std::min<std::size_t>(notifies.size(), 0xFF));
			converted.notify = allocator.allocate_array<target::XAnimNotifyInfo>(notifies.size());
			std::ranges::copy(notifies, converted.notify);
		}
	}

	void rig::add(rig_bone bone)
	{
		this->bones_.push_back(std::move(bone));
	}

	std::vector<bone_pose> rig::get_world(const std::vector<bone_pose>& local) const
	{
		std::vector<bone_pose> world;
		for (auto i = 0u; i < this->bones_.size(); i++)
		{
			world.push_back(this->bones_[i].parent ? combine(world[*this->bones_[i].parent], local[i]) : local[i]);
		}

		return world;
	}

	std::vector<bone_pose> rig::get_rest() const
	{
		std::vector<bone_pose> rest;
		std::ranges::transform(this->bones_, std::back_inserter(rest), &rig_bone::rest);
		return rest;
	}

	std::optional<std::uint32_t> rig::find(const std::string& name) const
	{
		const auto found = std::ranges::find(this->bones_, name, &rig_bone::name);
		return found == this->bones_.end() ? std::nullopt : std::optional(static_cast<std::uint32_t>(found - this->bones_.begin()));
	}

	const std::vector<rig_bone>& rig::bones() const
	{
		return this->bones_;
	}

	const XSkeleton* find_source_arms(const XAnim* idle)
	{
		const std::set<std::uint32_t> used(idle->boneNames, idle->boneNames + idle->boneNameCount);
		const XSkeleton* best = nullptr;
		std::pair<std::int64_t, std::int64_t> best_score;
		for (const auto* header : sound_mix::find_source_assets(ASSET_TYPE_XSKELETON))
		{
			const auto* skeleton = static_cast<const XSkeleton*>(header);
			const auto count = xmodel::count_bones(skeleton);
			if (!count || !skeleton->boneNames || !skeleton->baseMat)
			{
				continue;
			}

			const auto shared = std::count_if(skeleton->boneNames, skeleton->boneNames + count, [&](const std::uint32_t name) { return used.contains(name); });
			const auto score = std::pair(static_cast<std::int64_t>(shared), -static_cast<std::int64_t>(count));
			if (!best || score > best_score)
			{
				best = skeleton;
				best_score = score;
			}
		}

		return best;
	}

	std::optional<view_rigs> find_rigs(const XSkeleton* source)
	{
		const target::XModel* arms = nullptr;
		for (const auto* header : material::find_stock_assets(target::ASSET_TYPE_XMODEL))
		{
			const auto* model = static_cast<const target::XModel*>(header);
			if (model->numBones && model->boneNames && model->baseMat && std::string_view(zonetool::SL_ConvertToString(model->boneNames[0])) == "tag_view"
				&& (!arms || model->numBones > arms->numBones))
			{
				arms = model;
			}
		}

		if (!arms)
		{
			ZONETOOL_WARNING("BO3 has no view arms for \"%s\"", xhash_name(source->name).data());
			return {};
		}

		ZONETOOL_INFO("view arms: \"%s\" to \"%s\"", xhash_name(source->name).data(), arms->name);
		return view_rigs{make_rig(source), make_rig(arms)};
	}

	bool dump(const XAnim* asset, const view_rigs& rigs, const bool is_sway)
	{
		const auto name = xhash_name(asset->name);
		if (asset->streamKey || xanim::has_root_motion(asset) || !asset->numframes || !asset->framerate) // TODO: streamed animations
		{
			ZONETOOL_WARNING("weapon XAnim \"%s\" is not converted: %u bones, %u frames, streamed %d", name.data(), asset->boneNameCount, asset->numframes, asset->streamKey != nullptr);
			return false;
		}

		if (!mark_written(target::ASSET_TYPE_XANIMPARTS, name))
		{
			return !unusable_anims.contains(name);
		}

		auto tracks = track_reader(asset, rigs).read();
		if (tracks.empty() || tracks.size() > 0xFF)
		{
			ZONETOOL_WARNING("weapon XAnim \"%s\" has %zu usable bones", name.data(), tracks.size());
			unusable_anims.emplace(name);
			return false;
		}

		utils::memory::allocator allocator;
		auto* converted = allocator.allocate<target::XAnimParts>();
		converted->name = allocator.duplicate_string(name);
		converted->numframes = static_cast<std::uint16_t>(std::min(static_cast<std::uint32_t>(asset->numframes), 0xFFu));
		converted->framerate = asset->framerate * converted->numframes / asset->numframes;
		converted->frequency = asset->framerate / asset->numframes;
		converted->bLoop = asset->looping || is_sway;
		converted->assetType = is_sway ? target::XANIM_TYPE_ADDITIVE : asset->assetType;
		track_writer(std::move(tracks)).store(*converted, allocator);
		convert_notifies(asset, *converted, allocator);
		write_asset(target::ASSET_TYPE_XANIMPARTS, converted, name);
		return true;
	}
}

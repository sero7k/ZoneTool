#include <std_include.hpp>
#include "physics.hpp"
#include "../zone/layout_check.hpp"

namespace zonetool::t8
{
	void physpreset::read(zone_reader& reader, PhysPreset* asset)
	{
		check_layout(reader, *asset, {&asset->fx, &asset->impactFxTable, &asset->impactSoundsTable});
		reader.read_asset(ASSET_TYPE_FX, asset->fx);
		reader.read_asset(ASSET_TYPE_IMPACTSFXTABLE, asset->impactFxTable);
		reader.read_asset(ASSET_TYPE_IMPACTSOUNDSTABLE, asset->impactSoundsTable);
	}

	void ragdoll::read(zone_reader& reader, Ragdoll* asset)
	{
		check_layout(reader, *asset, {&asset->impactSoundsTable});
		reader.read_asset(ASSET_TYPE_IMPACTSOUNDSTABLE, asset->impactSoundsTable);
	}

	void read_phys_constraint(zone_reader& reader, PhysConstraintDef& constraint)
	{
		auto& records = constraint.records;
		check_layout(reader, constraint, {&constraint.material, &records[0].values, &records[1].values, &records[2].values,
			&records[3].values, &records[4].values, &records[5].values});
		reader.read_asset(ASSET_TYPE_MATERIAL, constraint.material);
		for (auto& record : records)
		{
			reader.read_array(record.values, 3, record.valueCount);
		}
	}

	void physconstraints::read(zone_reader& reader, PhysConstraints* asset)
	{
		check_layout(reader, *asset, {&asset->ragdoll, &asset->bodyInfo, &asset->constraints});
		reader.read_asset(ASSET_TYPE_RAGDOLL, asset->ragdoll);
		reader.read_array(asset->bodyInfo, 15);

		const auto constraints = reader.read_array(asset->constraints, 7, asset->constraintCount);
		for (auto i = 0u; constraints && i < asset->constraintCount; i++)
		{
			read_phys_constraint(reader, constraints[i]);
		}
	}

	void destructible_def::read(zone_reader& reader, DestructibleDef* asset)
	{
		check_layout(reader, *asset, {&asset->models[0], &asset->models[1], &asset->models[2], &asset->pieces});
		for (auto& model : asset->models)
		{
			reader.read_asset(ASSET_TYPE_XMODEL, model);
		}

		const auto pieces = reader.read_array(asset->pieces, 7, asset->pieceCount);
		for (auto i = 0; pieces && i < asset->pieceCount; i++)
		{
			auto& piece = pieces[i];
			for (auto& stage : piece.stages)
			{
				check_layout(reader, stage, {&stage.effect, &stage.physPreset, &stage.records});
				reader.read_asset(ASSET_TYPE_FX, stage.effect);
				reader.read_asset(ASSET_TYPE_PHYSPRESET, stage.physPreset);
				reader.read_array(stage.records, 7, stage.recordCount);
			}

			const auto tail = offsetof(DestructiblePiece, unknown230);
			check_pointers(reader, piece.unknown230, sizeof(piece) - tail, {&piece.physConstraints, &piece.burnEffect});
			reader.read_asset(ASSET_TYPE_PHYSCONSTRAINTS, piece.physConstraints);
			reader.read_asset(ASSET_TYPE_FX, piece.burnEffect);
		}
	}

	void sanim::read(zone_reader& reader, SAnim* asset)
	{
		check_layout(reader, *asset, {&asset->name, &asset->data, &asset->shots, &asset->events});
		reader.read_string(asset->name);

		if (const auto data = reader.read_array(asset->data, 7))
		{
			check_layout(reader, *data, {&data->data});
			reader.push_stream(XFILE_BLOCK_PHYSICAL);
			reader.read_array(data->data, 0xFFFF, data->dataSize);
			reader.pop_stream();
		}

		reader.read_array(asset->shots, 3, asset->shotCount);
		reader.read_array(asset->events, 3, asset->eventCount);
	}
}

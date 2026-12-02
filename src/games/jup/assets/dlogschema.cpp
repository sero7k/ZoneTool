#include <std_include.hpp>
#include "dlogschema.hpp"

namespace zonetool::jup
{
	namespace
	{
		template <typename Walk>
		void walk_hash_table(Walk& walk, DLogHashTable& table)
		{
			walk.array(table.list, table.count, 3);
		}

		template <typename Walk>
		void walk_endpoint(Walk& walk, DLogEndpoint& endpoint)
		{
			walk.string(endpoint.name);
			if (const auto params = walk.array(endpoint.params, endpoint.paramCount, 7))
			{
				for (auto i = 0; i < endpoint.paramCount; i++)
				{
					walk.string(params[i].name);
				}
			}
		}

		template <typename Walk>
		void walk_serializers(Walk& walk, DLogSerializer**& field, const int count)
		{
			if (const auto serializers = walk.array(field, count, 7))
			{
				for (auto i = 0; i < count; i++)
				{
					if (const auto serializer = walk.array(serializers[i], 1, 7))
					{
						walk.string(serializer->name);
					}
				}
			}
		}

		template <typename Walk>
		void walk_channel(Walk& walk, DLogChannel& channel)
		{
			walk.string(channel.name);
			walk_serializers(walk, channel.serializers, channel.serializerCount);
			walk_serializers(walk, channel.postSerializers, channel.postSerializerCount);
			if (const auto endpoint = walk.array(channel.endpoint, 1, 7))
			{
				walk_endpoint(walk, *endpoint);
			}
		}

		template <typename Walk>
		void walk_columns(Walk& walk, DLogColumn*& field, const int count)
		{
			const auto columns = walk.array(field, count, 7);
			if (!columns)
			{
				return;
			}

			for (auto i = 0; i < count; i++)
			{
				walk.string(columns[i].name);
				if (const auto enum_ref = walk.array(columns[i].enumRef, 1, 7))
				{
					walk.string(enum_ref->name);
					walk_hash_table(walk, enum_ref->values);
				}
			}
		}

		template <typename Walk>
		void walk_event(Walk& walk, DLogEvent& event)
		{
			walk.string(event.name);
			walk.string(event.unknown8);
			walk.string(event.unknown10);

			if (const auto rows = walk.array(event.rows, event.rowCount, 7))
			{
				for (auto i = 0; i < event.rowCount; i++)
				{
					walk.string(rows[i].name);
					walk.string(rows[i].type);
					walk_columns(walk, rows[i].columns, rows[i].columnCount);
					walk_hash_table(walk, rows[i].columnHashTable);
				}
			}

			walk_hash_table(walk, event.rowHashTable);
			walk_columns(walk, event.columns, event.columnCount);
			walk_hash_table(walk, event.columnHashTable);

			if (const auto refs = walk.array(event.channelRefs, event.channelRefCount, 7))
			{
				for (auto i = 0; i < event.channelRefCount; i++)
				{
					if (const auto channel = walk.array(refs[i].channel, 1, 7))
					{
						walk_channel(walk, *channel);
					}
					walk.string(refs[i].categoryName);
					for (auto& sample : refs[i].samples)
					{
						walk.string(sample.name);
					}
				}
			}

			walk.string(event.sampleGroup.name);
		}
	}

	template <typename Walk>
	void dlog_schema::walk(Walk walk, DLogSchema& asset)
	{
		walk.string(asset.project);

		if (const auto endpoints = walk.array(asset.endpoints, asset.endpointCount, 7))
		{
			for (auto i = 0; i < asset.endpointCount; i++)
			{
				walk_endpoint(walk, endpoints[i]);
			}
		}

		if (const auto channels = walk.array(asset.channels, asset.channelCount, 7))
		{
			for (auto i = 0; i < asset.channelCount; i++)
			{
				walk_channel(walk, channels[i]);
			}
		}

		if (const auto events = walk.array(asset.events, asset.eventCount, 7))
		{
			for (auto i = 0; i < asset.eventCount; i++)
			{
				walk_event(walk, events[i]);
			}
		}

		walk_hash_table(walk, asset.eventHashTable);
	}

	template class walked_asset<dlog_schema, DLogSchema, ASSET_TYPE_DLOG_SCHEMA>;
}

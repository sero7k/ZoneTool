#include <std_include.hpp>
#include "dlogschema.hpp"

namespace zonetool::sat
{
	namespace
	{
		template <typename Walk>
		void walk_hash_table(Walk& walk, DLogHashTable& table)
		{
			walk.shared_array(table.list, table.count, 3);
		}

		template <typename Walk>
		void walk_endpoint(Walk& walk, DLogEndpoint& endpoint)
		{
			walk.string(endpoint.name);
			if (const auto params = walk.shared_array(endpoint.params, endpoint.paramCount, 7))
			{
				for (auto i = 0; i < endpoint.paramCount; i++)
				{
					walk.string(params[i].name);
				}
			}
		}

		template <typename Walk>
		void walk_channel(Walk& walk, DLogChannel& channel)
		{
			walk.string(channel.name);
			if (const auto serializers = walk.shared_array(channel.serializers, channel.serializerCount, 7))
			{
				for (auto i = 0; i < channel.serializerCount; i++)
				{
					if (const auto serializer = walk.shared_array(serializers[i], 1, 7))
					{
						walk.string(serializer->name);
					}
				}
			}

			if (const auto endpoint = walk.shared_array(channel.endpoint, 1, 7))
			{
				walk_endpoint(walk, *endpoint);
			}
		}

		template <typename Walk>
		void walk_columns(Walk& walk, DLogColumn*& field, const int count)
		{
			const auto columns = walk.shared_array(field, count, 7);
			if (!columns)
			{
				return;
			}

			for (auto i = 0; i < count; i++)
			{
				walk.string(columns[i].name);
				if (const auto enum_ref = walk.shared_array(columns[i].enumRef, 1, 7))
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
			if (const auto strings = walk.shared_array(event.strings, event.stringCount, 7))
			{
				for (auto i = 0; i < event.stringCount; i++)
				{
					walk.string(strings[i].unknown0);
					walk.string(strings[i].unknown8);
				}
			}

			if (const auto rows = walk.shared_array(event.rows, event.rowCount, 7))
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

			if (const auto refs = walk.shared_array(event.channelRefs, event.channelRefCount, 7))
			{
				for (auto i = 0; i < event.channelRefCount; i++)
				{
					if (const auto channel = walk.shared_array(refs[i].channel, 1, 7))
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

		if (const auto endpoints = walk.shared_array(asset.endpoints, asset.endpointCount, 7))
		{
			for (auto i = 0; i < asset.endpointCount; i++)
			{
				walk_endpoint(walk, endpoints[i]);
			}
		}

		if (const auto channels = walk.shared_array(asset.channels, asset.channelCount, 7))
		{
			for (auto i = 0; i < asset.channelCount; i++)
			{
				walk_channel(walk, channels[i]);
			}
		}

		if (const auto events = walk.shared_array(asset.events, asset.eventCount, 7))
		{
			for (auto i = 0; i < asset.eventCount; i++)
			{
				walk_event(walk, events[i]);
			}
		}

		walk_hash_table(walk, asset.eventHashTable);
		walk_hash_table(walk, asset.unknown68);
	}

	template class walked_asset<dlog_schema, DLogSchema, ASSET_TYPE_DLOG_SCHEMA>;
}

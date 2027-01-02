#include <std_include.hpp>
#include "clip_source.hpp"
#include "clipmap.hpp"
#include "ladders.hpp"

namespace zonetool::h1::converter::t7::ladders
{
	namespace
	{
		using geometry::vec3;

		constexpr auto climb_script = R"(
	while ( true )
	{
		foreach ( player in GetPlayers() )
		{
			if ( IsAlive( player ) )
			{
				player update_ladder();
			}
		}

		wait( 0.05 );
	}
}

function add_ladder( bottom, normal, height, half_width )
{
	ladder = SpawnStruct();
	ladder.bottom = bottom;
	ladder.normal = normal;
	ladder.height = height;
	ladder.half_width = half_width;
	level.map_ladders[ level.map_ladders.size ] = ladder;
}

function is_at_ladder( ladder )
{
	offset = self.origin - ladder.bottom;
	distance = VectorDot( offset, ladder.normal );
	side = VectorDot( offset, ( 0 - ladder.normal[ 1 ], ladder.normal[ 0 ], 0 ) );
	return distance > 0 && distance < 24 && Abs( side ) < ladder.half_width + 8 && offset[ 2 ] > -16 && offset[ 2 ] < ladder.height + 4;
}

function find_ladder()
{
	foreach ( ladder in level.map_ladders )
	{
		if ( self is_at_ladder( ladder ) )
		{
			return ladder;
		}
	}

	return undefined;
}

function leap_off_ladder()
{
	if ( GetTime() >= self.ladder_leap_time || self IsOnGround() )
	{
		self.ladder_leap = undefined;
		return;
	}

	velocity = self GetVelocity();
	self SetVelocity( self.ladder_leap + ( 0, 0, velocity[ 2 ] ) );
}

function update_ladder()
{
	if ( isdefined( self.ladder_leap ) )
	{
		self leap_off_ladder();
		return;
	}

	ladder = self find_ladder();
	if ( !isdefined( ladder ) || self IsMantling() || self GetStance() == "prone" )
	{
		self.ladder_time = undefined;
		return;
	}

	move = self GetNormalizedMovement();
	angles = self GetPlayerAngles();
	facing = 0 - VectorDot( AnglesToForward( ( 0, angles[ 1 ], 0 ) ), ladder.normal );
	climb = move[ 0 ];
	if ( facing < 0 || angles[ 0 ] > 50 )
	{
		climb = 0 - climb;
	}

	if ( !isdefined( self.ladder_time ) )
	{
		if ( self IsOnGround() && ( climb <= 0.1 || facing < 0.5 ) )
		{
			return;
		}

		self.ladder_time = GetTime();
	}

	if ( self JumpButtonPressed() && GetTime() - self.ladder_time > 300 )
	{
		self.ladder_time = undefined;
		self.ladder_leap = ladder.normal * 160;
		self.ladder_leap_time = GetTime() + 300;
		self SetVelocity( self.ladder_leap + ( 0, 0, 120 ) );
		return;
	}

	if ( self IsOnGround() && self.origin[ 2 ] < ladder.bottom[ 2 ] + 16 )
	{
		if ( climb <= 0.1 )
		{
			self.ladder_time = undefined;
			return;
		}

		self SetOrigin( self.origin + ( 0, 0, 8 ) );
	}

	if ( self.origin[ 2 ] > ladder.bottom[ 2 ] + ladder.height - 6 && climb > 0.1 )
	{
		self SetVelocity( ( 0, 0, 160 ) - ladder.normal * 130 );
		return;
	}

	right = AnglesToRight( ( 0, angles[ 1 ], 0 ) );
	self SetVelocity( right * ( move[ 1 ] * 60 ) - ladder.normal * 40 + ( 0, 0, climb * 130 + 20 ) );
}
)"; // as in t9_t7

		bool is_ladder(const ClipInfo& info, const int material)
		{
			return info.materials[material].surfaceFlags & SURF_FLAG_LADDER;
		}

		std::vector<vec3> find_ladder_normals(const ClipInfo& info, const std::uint32_t index)
		{
			const auto& brush = info.bCollisionData.brushes[index];
			std::vector<vec3> normals;
			for (auto side = 0; side < 2; side++)
			{
				for (auto axis = 0; axis < 2; axis++)
				{
					if (is_ladder(info, brush.axialMaterialNum[side][axis]))
					{
						normals.emplace_back()[axis] = side ? 1.0f : -1.0f;
					}
				}
			}

			for (const auto& side : std::span(brush.sides, brush.numsides))
			{
				const auto& normal = info.planes[side.planeIndex].normal;
				if (is_ladder(info, side.materialNum) && std::abs(normal[2]) < 0.5f)
				{
					normals.push_back(geometry::to_vec3(normal));
				}
			}

			return normals;
		}

		std::optional<ladder> make_ladder(const std::vector<vec3>& corners, const vec3& normal)
		{
			const vec3 across{-normal[1], normal[0], 0.0f};
			geometry::box bounds;
			for (const auto& corner : corners)
			{
				bounds.include(vec3{geometry::dot(corner, normal), geometry::dot(corner, across), corner[2]});
			}

			const auto& [low, high] = bounds;
			const auto is_face = std::ranges::count_if(corners, [&](const vec3& corner) { return geometry::dot(corner, normal) > high[0] - 0.1f; }) >= 3;
			if (!is_face || high[1] - low[1] < high[0] - low[0]) // the thin sides of a ladder
			{
				return {};
			}

			const auto middle = (low[1] + high[1]) * 0.5f;
			return ladder{{normal[0] * high[0] + across[0] * middle, normal[1] * high[0] + across[1] * middle, low[2]}, normal, high[2] - low[2], (high[1] - low[1]) * 0.5f};
		}

		bool is_open(const map_source& map, const ladder& face) // the back of most ladders is in a wall
		{
			const auto get_point = [&](const float distance) { return vec3{face.bottom[0] + face.normal[0] * distance, face.bottom[1] + face.normal[1] * distance, face.bottom[2] + face.height * 0.5f}; };
			return !clipmap::is_blocked(map, get_point(1.0f), get_point(16.0f));
		}
	}

	std::vector<ladder> find(const map_source& map)
	{
		std::vector<ladder> ladders;
		const auto& info = map.clip_map->info;
		for (auto i = 0u; i < info.bCollisionData.numBrushes; i++)
		{
			const auto normals = find_ladder_normals(info, i);
			if (normals.empty())
			{
				continue;
			}

			const auto corners = clip_source::find_corners(clip_source::read_brush_planes(info, i));
			for (const auto& normal : normals)
			{
				if (const auto found = make_ladder(corners, normal); found && is_open(map, *found))
				{
					ladders.push_back(*found);
				}
			}
		}

		return ladders;
	}

	std::string make_script(const map_source& map)
	{
		const auto ladders = map.clip_map ? find(map) : std::vector<ladder>{};
		if (ladders.empty())
		{
			return {};
		}

		ZONETOOL_INFO("ladders \"%s\": %zu faces, the map script climbs them", map.name.data(), ladders.size());
		std::string text = "\nfunction climb_ladders()\n{\n\tlevel.map_ladders = [];\n";
		for (const auto& [bottom, normal, height, half_width] : ladders)
		{
			text += std::format("\tadd_ladder( ( {}, {}, {} ), ( {}, {}, 0 ), {}, {} );\n", bottom[0], bottom[1], bottom[2], normal[0], normal[1], height, half_width);
		}

		return text + climb_script;
	}
}

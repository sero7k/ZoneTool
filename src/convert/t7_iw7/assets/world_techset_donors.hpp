#pragma once

namespace zonetool::t7
{
	namespace converter::iw7::world_techset_donors
	{
		struct donor_constant
		{
			const char* name;
			unsigned int hash;
			float literal[4];
		};

		struct donor_texture
		{
			unsigned int type_hash;
			unsigned char semantic;
			unsigned char sampler_state;
			unsigned char first_character;
			unsigned char last_character;
			const char* stock_image;
		};

		struct donor_file
		{
			const unsigned char* data;
			std::size_t size;
		};

		struct techset_donor
		{
			const char* techset;
			const char* source;
			unsigned char game_flags;
			unsigned char state_flags;
			unsigned char camera_region;
			unsigned char material_type;
			unsigned char sort_key;
			unsigned char render_flags;
			unsigned char atlas_rows;
			unsigned char atlas_columns;
			const donor_constant* constants;
			std::size_t constant_count;
			const donor_texture* textures;
			std::size_t texture_count;
			donor_file statebits;
			donor_file statebitsmap;
			donor_file cbi;
			donor_file cbt;
		};

		const techset_donor* find(std::string_view techset);
		const techset_donor* find(std::string_view techset, unsigned char camera_region);
	}
}

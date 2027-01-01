games = {
	known = {"h1", "h2", "iw3", "iw4", "iw5", "iw6", "iw7", "iw8", "s1", "s2", "s4", "t7", "t8", "t9", "iw9", "jup", "t10", "sat"},
	enabled = {},
	dependencies = {
		h1 = function()
			dependencies.includes(directxtex)
			gsc_tool.use_engine("h1")
		end,
		h2 = function()
			dependencies.includes(directxtex)
			gsc_tool.use_engine("h2")
		end,
		s1 = function()
			dependencies.includes(directxtex)
			gsc_tool.use_engine("s1")
		end,
		s2 = function()
			dependencies.includes(directxtex)
			gsc_tool.use_engine("s2")
		end,
		iw3 = function()
			dependencies.includes(zlib)
		end,
		iw4 = function()
			dependencies.includes(zlib)
		end,
		iw5 = function()
			dependencies.includes(zlib)
		end,
		iw6 = function()
			dependencies.includes(directxtex)
			gsc_tool.use_engine("iw6")
		end,
		iw7 = function()
			dependencies.includes(directxtex)
			gsc_tool.use_engine("iw7")
		end,
		iw8 = function()
			dependencies.includes(directxtex, opus, flac)
			gsc_tool.use_engine("iw8")
		end,
		s4 = function()
			dependencies.includes(directxtex)
		end,
		t7 = function()
			dependencies.includes(zlib, lz4)
		end,
		t8 = function()
			dependencies.use(directxtex, lz4)
		end,
		t9 = function()
			dependencies.includes(directxtex)
		end,
		iw9 = function()
			dependencies.includes(directxtex)
		end,
		jup = function()
			dependencies.includes(directxtex)
		end,
		t10 = function()
			dependencies.includes(directxtex)
		end,
		sat = function()
			dependencies.includes(directxtex)
		end,
	},
	converter_games = {
		iw8_backport = {"iw8", "iw8"},
	},
	converter_requires = {
		s1_h2 = {"h1"},
		s1_s2 = {"h1"},
		t7_h1 = {"iw7"},
		t8_t7 = {"t9"},
		iw6_iw7 = {"h1"},
	},
	converter_stages = {
		t8_t7 = {"t8_t9", "t9_t7"},
		iw3_h1 = {"iw3_iw4", "iw4_iw5", "iw5_h1"},
		iw3_iw6 = {"iw3_iw4", "iw4_iw5", "iw5_iw6"},
		iw3_iw7 = {"iw3_iw4", "iw4_iw5", "iw5_iw7"},
		iw4_h1 = {"iw4_iw5", "iw5_h1"},
		iw4_iw6 = {"iw4_iw5", "iw5_iw6"},
		iw4_iw7 = {"iw4_iw5", "iw5_iw7"},
		t7_h1 = {"t7_iw7", "iw7_h1"},
	},
	converter_dependencies = {
		s1_s2 = function()
			games.dependencies.h1()
		end,
		h1_s2 = function()
			dependencies.includes(shader_tool)
		end,
		h1_t7 = function()
			dependencies.use(shader_tool, directxtex, flac)
			gsc_tool.import_engine("h1")
			gsc_tool.import_arc()
		end,
		h2_h1 = function()
			dependencies.includes(shader_tool)
		end,
		iw6_h1 = function()
			dependencies.includes(shader_tool)
		end,
		iw6_iw7 = function()
			games.dependencies.h1()
			dependencies.includes(shader_tool)
		end,
		iw7_iw8 = function()
			gsc_tool.use_engine("iw7")
			gsc_tool.use_engine("iw8")
		end,
		iw7_h1 = function()
			dependencies.includes(shader_tool)
			gsc_tool.use_engine("iw7")
			gsc_tool.use_engine("h1")
		end,
		iw8_iw7 = function()
			gsc_tool.use_engine("iw8")
			gsc_tool.use_engine("iw7")
		end,
		iw8_h1 = function()
			dependencies.includes(shader_tool)
			gsc_tool.use_engine("iw8")
			gsc_tool.use_engine("h1")
		end,
		iw3_h1 = function()
			gsc_tool.use_engine("iw5")
		end,
		iw3_iw6 = function()
			dependencies.includes(shader_tool, directxtex)
			gsc_tool.use_engine("iw5")
		end,
		iw3_iw7 = function()
			gsc_tool.use_engine("iw5")
			gsc_tool.use_engine("iw7")
		end,
		iw4_h1 = function()
			gsc_tool.use_engine("iw5")
		end,
		iw4_iw6 = function()
			dependencies.includes(shader_tool, directxtex)
			gsc_tool.use_engine("iw5")
		end,
		iw4_iw7 = function()
			gsc_tool.use_engine("iw5")
			gsc_tool.use_engine("iw7")
		end,
		s4_iw8 = function()
			gsc_tool.use_engine("s4")
			gsc_tool.use_engine("iw8")
		end,
		iw5_h1 = function()
			gsc_tool.use_engine("iw5")
		end,
		iw5_iw6 = function()
			dependencies.includes(shader_tool, directxtex)
			gsc_tool.use_engine("iw5")
			gsc_tool.use_engine("iw6")
		end,
		iw5_iw7 = function()
			dependencies.includes(flac)
			gsc_tool.use_engine("iw5")
			gsc_tool.use_engine("iw7")
		end,
		t7_h1 = function()
			dependencies.use(shader_tool, directxtex)
			gsc_tool.import_engine("iw7")
			gsc_tool.import_engine("h1")
			gsc_tool.import_engine("t7")
		end,
		t7_iw7 = function()
			dependencies.includes(shader_tool, directxtex)
			dependson {"DirectXTex"}
			includedirs {directxtex.shaders}
			gsc_tool.use_engine("iw7")
		end,
		t9_iw8 = function()
			gsc_tool.use_engine("iw8")
		end,
		t9_t7 = function()
			dependencies.use(opus, flac)
			gsc_tool.import_arc()
		end,
		t8_t7 = function()
			games.dependencies.t9()
			dependencies.use(opus, flac)
			gsc_tool.import_arc()
		end,
		iw8_iw9 = function()
			gsc_tool.use_engine("iw8")
			gsc_tool.use_engine("iw9")
		end,
		jup_t10 = function()
			gsc_tool.use_engine("iw9")
		end,
	},
}

local function select_games()
	local requested = _OPTIONS["games"] or "h1"
	if requested == "all" then
		return games.known
	end

	local selected = {}
	for name in requested:gmatch("[^,+%s]+") do
		if not table.contains(games.known, name) then
			error("Unknown game \"" .. name .. "\". Known games: " .. table.concat(games.known, ", "))
		end
		table.insert(selected, name)
	end
	return selected
end

games.enabled = select_games()

function games.requirements_met(name)
	for _, required in ipairs(games.converter_requires[name] or {}) do
		if not table.contains(games.enabled, required) then
			return false
		end
	end
	return true
end

function games.converters()
	if _OPTIONS["no-convert"] then
		return {}
	end

	local converters = {}
	for _, dir in ipairs(os.matchdirs("src/convert/*")) do
		local name = path.getname(dir)
		local source, target = name:match("^(%w+)_(%w+)$")
		if games.converter_games[name] then
			source, target = table.unpack(games.converter_games[name])
		end
		if source and os.isfile(path.join(dir, "converter.cpp")) and table.contains(games.enabled, source) and table.contains(games.enabled, target) and games.requirements_met(name) then
			table.insert(converters, {name = name, source = source, target = target})
		end
	end
	return converters
end

function games.write_enabled_header()
	local lines = {"#pragma once", ""}

	local game_list = {}
	for _, name in ipairs(games.enabled) do
		table.insert(game_list, "x(" .. name .. ")")
	end
	table.insert(lines, "#define ZONETOOL_GAMES(x) " .. table.concat(game_list, " "))

	local converter_list = {}
	for _, converter in ipairs(games.converters()) do
		table.insert(converter_list, "x(" .. converter.name .. ")")
	end
	table.insert(lines, "#define ZONETOOL_CONVERTERS(x) " .. table.concat(converter_list, " "))

	local content = table.concat(lines, "\n") .. "\n"
	local folder = path.join(_MAIN_SCRIPT_DIR, build_directory, "generated")
	local file = path.join(folder, "enabled_games.hpp")

	if io.readfile(file) ~= content then
		os.mkdir(folder)
		io.writefile(file, content)
	end
end

local function game_project(name)
	project("game-" .. name)
		kind "StaticLib"
		language "C++"

		pchheader "std_include.hpp"
		pchsource("src/games/" .. name .. "/std_include.cpp")

		files {
			"src/games/" .. name .. "/**.hpp",
			"src/games/" .. name .. "/**.cpp",
		}

		includedirs {
			"src/games/" .. name,
			"src/games",
			"src/core",
			"src/common",
			"src",
		}

		core.includes()
		games.dependencies[name]()
end

function games.shared_stages()
	local used = {}
	for _, converter in ipairs(games.converters()) do
		for _, stage in ipairs(games.converter_stages[converter.name] or {}) do
			if stage == "iw3_iw4" or stage == "iw4_iw5" then
				used[stage] = true
			end
		end
	end

	local result = {}
	for _, stage in ipairs({"iw3_iw4", "iw4_iw5"}) do
		if used[stage] then
			table.insert(result, stage)
		end
	end
	return result
end

local function stage_project(name)
	local source, target = name:match("^(%w+)_(%w+)$")

	project("convert-" .. name:gsub("_", "-"))
		kind "StaticLib"
		language "C++"

		pchheader "std_include.hpp"
		pchsource("src/convert/" .. name .. "/std_include.cpp")

		files {
			"src/convert/" .. name .. "/**.hpp",
			"src/convert/" .. name .. "/**.cpp",
		}

		includedirs {
			"src/convert/" .. name,
			"src/convert",
			"src/games",
			"src/core",
			"src/common",
			"src",
		}

		core.includes()
		games.dependencies[source]()
		games.dependencies[target]()
end

local function converter_project(converter)
	local name = converter.name

	project("convert-" .. name:gsub("_", "-"))
		kind "StaticLib"
		language "C++"

		pchheader "std_include.hpp"
		pchsource("src/convert/" .. name .. "/std_include.cpp")

		files {
			"src/convert/" .. name .. "/**.hpp",
			"src/convert/" .. name .. "/**.cpp",
		}

		local enabled_converters = {}
		for _, enabled in ipairs(games.converters()) do
			table.insert(enabled_converters, enabled.name)
		end

		local shared = games.shared_stages()
		for _, stage in ipairs(games.converter_stages[name] or {}) do
			if not table.contains(enabled_converters, stage) and not table.contains(shared, stage) then
				files {
					"src/convert/" .. stage .. "/**.hpp",
					"src/convert/" .. stage .. "/**.cpp",
				}
				removefiles {
					"src/convert/" .. stage .. "/converter.*",
					"src/convert/" .. stage .. "/std_include.*",
				}
			end
		end

		includedirs {
			"src/convert/" .. name,
			"src/convert",
			"src/games",
			"src/core",
			"src/common",
			"src",
		}

		core.includes()
		games.dependencies[converter.source]()
		games.dependencies[converter.target]()

		if games.converter_dependencies[name] then
			games.converter_dependencies[name]()
		end
end

function games.projects()
	group "Games"
	for _, name in ipairs(games.enabled) do
		game_project(name)
	end

	group "Converters"
	for _, stage in ipairs(games.shared_stages()) do
		stage_project(stage)
	end

	for _, converter in ipairs(games.converters()) do
		converter_project(converter)
	end

	group ""
end

function games.import()
	for _, name in ipairs(games.enabled) do
		links {"game-" .. name}
	end

	for _, stage in ipairs(games.shared_stages()) do
		links {"convert-" .. stage:gsub("_", "-")}
	end

	for _, converter in ipairs(games.converters()) do
		links {"convert-" .. converter.name:gsub("_", "-")}
	end
end

gsc_tool = {
	source = path.join(dependencies.basePath, "gsc-tool"),
	engines = {},
}

local engine_sources = {
	h1 = "h1",
	h2 = "h2",
	iw5 = "iw5_pc",
	iw6 = "iw6_pc",
	iw7 = "iw7",
	iw8 = "iw8",
	iw9 = "iw9",
	s1 = "s1_pc",
	s2 = "s2",
	s4 = "s4",
	t7 = "t7",
}

local treyarch_engines = {t7 = true}

function gsc_tool.import()
	links {"xsk-gsc-utils"}
	if next(gsc_tool.engines) ~= nil then
		links {"xsk-gsc-common"}
		local names = table.keys(gsc_tool.engines)
		table.sort(names)
		if gsc_tool.uses_treyarch_engine() then
			links {"xsk-arc-common"}
		end
		for _, name in ipairs(names) do
			links {"xsk-gsc-" .. name}
		end
	end
	gsc_tool.includes()
end

function gsc_tool.uses_treyarch_engine()
	for name in pairs(gsc_tool.engines) do
		if treyarch_engines[name] then
			return true
		end
	end

	return false
end

function gsc_tool.use_engine(game)
	gsc_tool.engines[game] = true
	dependencies.used[gsc_tool] = true
	gsc_tool.includes()
end

function gsc_tool.import_engine(game)
	gsc_tool.use_engine(game)
	gsc_tool.import()
end

function gsc_tool.import_arc()
	gsc_tool.arc = true
	dependencies.used[gsc_tool] = true
	links {"xsk-arc"}
	gsc_tool.import()
end

function gsc_tool.includes()
	includedirs {
		path.join(gsc_tool.source, "include"),
	}
end

local function engine_project(name)
	local engine = engine_sources[name]
	local folder = treyarch_engines[name] and "arc" or "gsc"

	project("xsk-gsc-" .. name)
		kind "StaticLib"
		language "C++"
		warnings "Off"

		filter "action:vs*"
			buildoptions "/Zc:__cplusplus"
		filter {}

		files {
			path.join(gsc_tool.source, "include/xsk/" .. folder .. "/engine/" .. engine .. ".hpp"),
			path.join(gsc_tool.source, "src/" .. folder .. "/engine/" .. engine .. ".cpp"),
			path.join(gsc_tool.source, "src/" .. folder .. "/engine/" .. engine .. "_*.cpp"),
		}

		gsc_tool.includes()
end

function gsc_tool.project()
	project "xsk-gsc-utils"
		kind "StaticLib"
		language "C++"
		warnings "Off"

		files {
			path.join(gsc_tool.source, "include/xsk/utils/*.hpp"),
			path.join(gsc_tool.source, "src/utils/*.cpp"),
		}

		gsc_tool.includes()
		zlib.includes()

	if gsc_tool.arc then
		project "xsk-arc"
			kind "StaticLib"
			language "C++"
			warnings "Off"

			filter "action:vs*"
				buildoptions "/Zc:__cplusplus"
			filter {}

			files {
				path.join(gsc_tool.source, "include/xsk/arc/**.hpp"),
				path.join(gsc_tool.source, "src/arc/**.cpp"),
			}

			gsc_tool.includes()
	end

	if next(gsc_tool.engines) == nil then
		return
	end

	project "xsk-gsc-common"
		kind "StaticLib"
		language "C++"
		warnings "Off"

		filter "action:vs*"
			buildoptions "/Zc:__cplusplus"
		filter {}

		files {
			path.join(gsc_tool.source, "include/xsk/stdinc.hpp"),
			path.join(gsc_tool.source, "src/gsc/*.cpp"),
			path.join(gsc_tool.source, "src/gsc/common/*.cpp"),
			path.join(gsc_tool.source, "include/xsk/gsc/common/*.hpp"),
		}

		gsc_tool.includes()

	if gsc_tool.uses_treyarch_engine() then
		project "xsk-arc-common"
			kind "StaticLib"
			language "C++"
			warnings "Off"

			filter "action:vs*"
				buildoptions "/Zc:__cplusplus"
			filter {}

			files {
				path.join(gsc_tool.source, "src/arc/*.cpp"),
				path.join(gsc_tool.source, "src/arc/common/*.cpp"),
				path.join(gsc_tool.source, "include/xsk/arc/common/*.hpp"),
			}

			gsc_tool.includes()
	end

	local names = table.keys(gsc_tool.engines)
	table.sort(names)

	for _, name in ipairs(names) do
		engine_project(name)
	end
end

table.insert(dependencies, gsc_tool)

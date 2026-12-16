function AppendPkgConfigLibraries(Package)
	local Result, Err = os.outputof("pkg-config --libs " .. Package) 
	if not Result or Result == "" then 
		error("pkg-config failed for '" .. Package .. "': " .. (Err or "unknown error")) 
	end
	
	local Libraries = {} 
	
	for Token in Result:gmatch("%S+") do 
		if Token:sub(1, 2) == "-l" then 
			table.insert(Libraries, Token:sub(3)) 
		end
	end 
	
	links(Libraries) 
end

project "Saturn-Editor"
	location ""
	language "C++"
	cppdialect "C++23"
	staticruntime "off"
	warnings "Default"
	kind "ConsoleApp"

	targetdir ("../bin/" .. outputdir .. "/%{prj.name}")
	objdir ("../bin-int/" .. outputdir .. "/%{prj.name}")

	pchsource "../Saturn/src/sppch.cpp"

	filter "action:xcode4"
   		pchheader "../Saturn/src/sppch.h"

	filter "not action:xcode4"
		pchheader "sppch.h"

	filter {}

	defines
	{
		"SAT_HAS_EDITOR",
		"TRACY_ENABLE",
		"TRACY_DELAYED_INIT",
		"TRACY_MANUAL_LIFETIME",
		"SATURN_SS_IMPORT"
	}

	files
	{
		"src/**.h",
		"src/**.cpp",

		"../Saturn/src/sppch.cpp"
	}

	includedirs
	{
		"../Saturn/vendor/spdlog/include",
		"../Saturn/src",
		"../Saturn/vendor",
		os.getenv('VULKAN_SDK') .. "/include/vulkan",
		os.getenv('VULKAN_SDK') .. "/include",
		"%{IncludeDir.ImGui}",
		"%{IncludeDir.glm}",
		"%{IncludeDir.entt}",
		"%{IncludeDir.assimp}",
		"%{IncludeDir.glslc}",
		"%{IncludeDir.shaderc}",
		"%{IncludeDir.SPIRV_Cross}",
		"%{IncludeDir.vma}",
		"%{IncludeDir.JoltPhys}",
		"%{IncludeDir.Optick}",
		"%{IncludeDir.ImGuizmo}",
		"%{IncludeDir.ImSpinner}",
		"%{IncludeDir.Filewatch}",
		"%{IncludeDir.MiniAudio}",
		"%{IncludeDir.yaml_cpp}",
		"%{IncludeDir.ImguiNodeEditor}",
		"%{IncludeDir.Tracy}",
		"%{IncludeDir.KTX_Software}",
		"%{IncludeDir.Recast}",
		"%{IncludeDir.acl}",
		"%{IncludeDir.rtm}",
		"%{IncludeDir.freetype}",
		"%{IncludeDir.MSDF}",
		"%{IncludeDir.MSDFAG}",
		"%{IncludeDir.ImTimeline}",
		"%{IncludeDir.libzip}",
		"%{IncludeDir.ImGuiColorTextEdit}",
		"%{IncludeDir.CrashCatch}",

		"%{IncludeDir.SharedStorage}"
	}

	links
	{
		"Saturn"
	}

	filter { "options:onlineapi=steam" }
		includedirs
		{
			"%{IncludeDir.Steamworks}"
		}

		defines 
		{
			"SAT_WITH_STEAM"
		}

	filter "configurations:Debug-ASan"
		sanitize { "Address" }

	filter "system:windows"
		systemversion "latest"

		defines
		{
			"SAT_PLATFORM_WINDOWS",
			"_CRT_SECURE_NO_WARNINGS",
		}

		files 
		{
			"../Saturn/visualisers/*.natvis",
			"../Saturn/src/Saturn/Entry/Windows/**.cpp",
			"content/Dist/Windows/Saturn-Editor.rc",
		}

		filter { "options:onlineapi=steam", "system:windows" }
			postbuildcommands
			{
				'{COPYFILE} "../Saturn/vendor/steamworks/Bin/Windows/steam_api64.dll" "%{cfg.targetdir}"'
			}

		filter { "configurations:Debug or configurations:Debug-ASan" }
			defines "SAT_DEBUG"
			runtime "Debug"
			symbols "on"

			filter { "configurations:Debug or configurations:Debug-ASan", "system:windows" }
				postbuildcommands 
				{ 
					'{COPYFILE} "../Saturn/vendor/assimp/bin/Debug/assimp-vc143-mtd.dll" "%{cfg.targetdir}"',
					'{COPYFILE} "../bin/Debug-windows-x86_64/Saturn-SharedStorage/Saturn-SharedStorage.dll" "%{cfg.targetdir}"',
				}

				links 
				{
					"../Saturn/vendor/libzip/bin/Debug-Windows/libzip.lib"					
				}

		filter "configurations:Release"
			defines "SAT_RELEASE"
			runtime "Release"
		--	optimize "on"

			filter { "configurations:Release", "system:windows" }
				postbuildcommands 
				{ 
					'{COPYFILE} "../bin/Release-windows-x86_64/Saturn-SharedStorage/Saturn-SharedStorage.dll" "%{cfg.targetdir}"',
					'{COPYFILE} "../Saturn/vendor/assimp/bin/Release/assimp-vc143-mt.dll" "%{cfg.targetdir}"',
				}

				links 
				{
					"../Saturn/vendor/libzip/bin/Release-Windows/libzip.lib"					
				}

		filter "configurations:Dist"
			kind "WindowedApp"

			removedefines { "SATURN_SS_IMPORT" }
			defines { "SATURN_SS_STATIC" }

	filter "system:linux"
		systemversion "latest"
		linkgroups "On"

		runpathdirs 
		{
			"%{cfg.targetdir}",
			os.getenv('VULKAN_SDK') .. "/lib",
			"../Saturn/vendor/assimp/bin/"
		}

		defines
		{
			"SAT_PLATFORM_LINUX"
		}

		links
		{
			"pthread",
			"dl",
			"m",
			"xcb",
			"xcb-keysyms",
			"Xrandr",
			"xcb-randr",
			"vulkan",
			"xkbcommon",
			"xkbcommon-x11",
			"xcb-cursor"
		}

		libdirs
		{
			"../Saturn/vendor/assimp/bin",
			os.getenv('VULKAN_SDK') .. "/lib",
		}

		links 
		{
			"ImGui",
			"SPIRV-Cross",
			"yaml-cpp",
			"Tracy",
			"zlib",
			"Recast",
			"MSDF-Atlas-Gen",
			"MSDFGen",
			"Freetype",
			"JoltPhysics",
			"NativeFileDialogExtended",
			"ImTimeline",

			"Saturn-SharedStorage",
		}

		if os.target() == "linux" then
			AppendPkgConfigLibraries("gtk+-3.0")
		end

		filter "system:linux"
			links
			{
				"assimp",
				"shaderc_shared",
				"zip",
				"SPIRV"
			}

		filter "system:linux"
			files 
			{
				"../Saturn/src/Saturn/Entry/Unix/**.cpp",
			}

		filter { "system:linux", "configurations:not Dist" }
			postbuildcommands
			{
				'{COPYFILE} "../Saturn/vendor/assimp/bin/libassimp.so" "%{cfg.targetdir}/libassimp.so.5"',
			}

	filter "system:macosx"
		kind "WindowedApp"

		runpathdirs 
		{
			"%{cfg.targetdir}",
			"/System/Library/Frameworks",
			"/System/Library/PrivateFrameworks",
		}

		defines
		{
			"SAT_PLATFORM_MACOS"
		}

		files 
		{
			"../Saturn/src/Saturn/Entry/Unix/**.cpp",
		}

		libdirs
		{
			"../Saturn/vendor/assimp/bin",
			"../Saturn/vendor/libzip/bin/macOS-AArch64",
			os.getenv('VULKAN_SDK') .. "/lib",
		}

		links 
		{
			"vulkan",
			"assimp",
			"shaderc_shared",
			"zip",

			"ImGui",
			"SPIRV-Cross",
			"yaml-cpp",
			"Tracy",
			"zlib",
			"Recast",
			"MSDF-Atlas-Gen",
			"MSDFGen",
			"Freetype",
			"JoltPhysics",
			"NativeFileDialogExtended",
			"ImTimeline",

			"Saturn-SharedStorage",

			"Cocoa.framework",
			"CoreFoundation.framework",
			"IOKit.framework",
			"CoreVideo.framework",
			"CoreAudio.framework",
			"QuartzCore.framework",
			"UniformTypeIdentifiers.framework",
		}

		externalincludedirs
		{
			"../Saturn/vendor/spdlog/include",
			"../Saturn/src",
			"../Saturn/vendor",
			os.getenv('VULKAN_SDK') .. "/include/vulkan",
			os.getenv('VULKAN_SDK') .. "/include",
			"%{IncludeDir.ImGui}",
			"%{IncludeDir.glm}",
			"%{IncludeDir.entt}",
			"%{IncludeDir.assimp}",
			"%{IncludeDir.glslc}",
			"%{IncludeDir.shaderc}",
			"%{IncludeDir.SPIRV_Cross}",
			"%{IncludeDir.vma}",
			"%{IncludeDir.JoltPhys}",
			"%{IncludeDir.Optick}",
			"%{IncludeDir.ImGuizmo}",
			"%{IncludeDir.ImSpinner}",
			"%{IncludeDir.Filewatch}",
			"%{IncludeDir.MiniAudio}",
			"%{IncludeDir.yaml_cpp}",
			"%{IncludeDir.ImguiNodeEditor}",
			"%{IncludeDir.Tracy}",
			"%{IncludeDir.KTX_Software}",
			"%{IncludeDir.Recast}",
			"%{IncludeDir.acl}",
			"%{IncludeDir.rtm}",
			"%{IncludeDir.freetype}",
			"%{IncludeDir.MSDF}",
			"%{IncludeDir.MSDFAG}",
			"%{IncludeDir.ImTimeline}",
			"%{IncludeDir.libzip}",
			"%{IncludeDir.ImGuiColorTextEdit}",
			"%{IncludeDir.CrashCatch}",

			"%{IncludeDir.SharedStorage}"
		}

		filter "action:xcode4"
			files 
			{
				"content/Dist/macOS/Info.plist",
				"content/Dist/macOS/Entitlements.plist",
			}

			xcodebuildsettings
			{
				["PRODUCT_BUNDLE_IDENTIFIER"] = 'dev.0xsmft.Saturn',
				["CODE_SIGN_STYLE"] = "Automatic",
				["INFOPLIST_FILE"] = "content/Dist/macOS/Info.plist",
				["CODE_SIGN_ENTITLEMENTS"] = "content/Dist/macOS/Entitlements.plist",
				["LD_RUNPATH_SEARCH_PATHS"] = "$(inherited) @executable_path/../Frameworks @rpath /System/Library/Frameworks",
			}

		filter {}

		filter { "system:macosx", "configurations:Debug" }
			local vulkanSDKPath = os.getenv('VULKAN_SDK')

			postbuildcommands 
			{
				'{MKDIR} "%{cfg.targetdir}/Saturn-Editor.app/Contents/Frameworks"',
				'{MKDIR} "%{cfg.targetdir}/Saturn-Editor.app/Contents/Resources"',

			    '{COPYFILE} "../Saturn-Editor/content/Icons/SaturnIcon.icns" "%{cfg.targetdir}/Saturn-Editor.app/Contents/Resources/"',

				'{COPYFILE} "../bin/Debug-macosx-AARCH64/Saturn-SharedStorage/libSaturn-SharedStorage.dylib" "%{cfg.targetdir}/Saturn-Editor.app/Contents/Frameworks/"',
				'{COPYFILE} "../Saturn/vendor/assimp/bin/libassimp.dylib" "%{cfg.targetdir}/Saturn-Editor.app/Contents/Frameworks/"',
				'{COPYFILE} "../Saturn/vendor/assimp/bin/libassimp.5.dylib" "%{cfg.targetdir}/Saturn-Editor.app/Contents/Frameworks/"',
				'{COPYFILE} "' .. vulkanSDKPath .. '/lib/libshaderc_shared.1.dylib" "%{cfg.targetdir}/Saturn-Editor.app/Contents/Frameworks/"',
				'{COPYFILE} "' .. vulkanSDKPath .. '/lib/libvulkan.1.dylib" "%{cfg.targetdir}/Saturn-Editor.app/Contents/Frameworks/"',
			}

		filter { "system:macosx", "configurations:Release" }
			local vulkanSDKPath = os.getenv('VULKAN_SDK')

			postbuildcommands 
			{
				'{MKDIR} "%{cfg.targetdir}/Saturn-Editor.app/Contents/Frameworks"',
				'{MKDIR} "%{cfg.targetdir}/Saturn-Editor.app/Contents/Resources"',

			    '{COPYFILE} "../Saturn-Editor/content/Icons/SaturnIcon.icns" "%{cfg.targetdir}/Saturn-Editor.app/Contents/Resources/"',

				'{COPYFILE} "../bin/Release-macosx-AARCH64/Saturn-SharedStorage/libSaturn-SharedStorage.dylib" "%{cfg.targetdir}/Saturn-Editor.app/Contents/Frameworks/"',
				'{COPYFILE} "../Saturn/vendor/assimp/bin/libassimp.dylib" "%{cfg.targetdir}/Saturn-Editor.app/Contents/Frameworks/"',
				'{COPYFILE} "../Saturn/vendor/assimp/bin/libassimp.5.dylib" "%{cfg.targetdir}/Saturn-Editor.app/Contents/Frameworks/"',
				'{COPYFILE} "' .. vulkanSDKPath .. '/lib/libshaderc_shared.1.dylib" "%{cfg.targetdir}/Saturn-Editor.app/Contents/Frameworks/"',
				'{COPYFILE} "' .. vulkanSDKPath .. '/lib/libvulkan.1.dylib" "%{cfg.targetdir}/Saturn-Editor.app/Contents/Frameworks/"',
			}

	filter "configurations:Debug"
		defines "SAT_DEBUG"
		runtime "Debug"
		symbols "on"

	filter "configurations:Release"
		defines "SAT_RELEASE"
		runtime "Release"
		optimize "off"
		symbols "on"

	filter "configurations:Dist"
		defines "SAT_DIST"
		runtime "Release"
		optimize "on"
		symbols "off"

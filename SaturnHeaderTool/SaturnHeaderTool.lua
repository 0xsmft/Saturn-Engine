project "SaturnHeaderTool"
	location ""
	language "C++"
	kind "ConsoleApp"
	cppdialect "C++23"
	staticruntime "off"
	warnings "Default"

	targetdir( "../bin/" .. outputdir .. "/%{prj.name}" )
	objdir( "../bin-int/" .. outputdir .. "/%{prj.name}" )

	files
	{
		"src/**.h",
		"src/**.cpp"
	}
	
	includedirs
	{
		"src",

		"../Saturn/vendor/spdlog/include",
		"../Saturn/src",
		"../Saturn/vendor",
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
		os.getenv('VULKAN_SDK') .. "/include/vulkan",
		os.getenv('VULKAN_SDK') .. "/include",
		"%{IncludeDir.ImGuizmo}",
		"%{IncludeDir.ImSpinner}",
		"%{IncludeDir.Filewatch}",
		"%{IncludeDir.MiniAudio}",
		"%{IncludeDir.ImguiNodeEditor}",
		"%{IncludeDir.Tracy}",
		"%{IncludeDir.Recast}",
		"%{IncludeDir.freetype}",
		"%{IncludeDir.MSDF}",
		"%{IncludeDir.MSDFAG}",
		"%{IncludeDir.acl}",
		"%{IncludeDir.rtm}",

		"%{IncludeDir.SharedStorage}"
	}

	filter "system:windows"
		systemversion "latest"

		defines
		{
			"SAT_PLATFORM_WINDOWS"
		}

		files
		{
			"Dist/Windows/SaturnHeaderTool.rc",
		}

	filter "system:linux"
		systemversion "latest"

		defines
		{
			"SAT_PLATFORM_LINUX"
		}

	filter "system:macosx"
		systemversion "latest"

		defines
		{
			"SAT_PLATFORM_MACOS"
		}

		externalincludedirs 
		{
			"../Saturn/vendor/spdlog/include",
			"../Saturn/src",
			"../Saturn/vendor",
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
			os.getenv('VULKAN_SDK') .. "/include/vulkan",
			os.getenv('VULKAN_SDK') .. "/include",
			"%{IncludeDir.ImGuizmo}",
			"%{IncludeDir.ImSpinner}",
			"%{IncludeDir.Filewatch}",
			"%{IncludeDir.MiniAudio}",
			"%{IncludeDir.ImguiNodeEditor}",
			"%{IncludeDir.Tracy}",
			"%{IncludeDir.Recast}",
			"%{IncludeDir.freetype}",
			"%{IncludeDir.MSDF}",
			"%{IncludeDir.MSDFAG}",
			"%{IncludeDir.acl}",
			"%{IncludeDir.rtm}",

			"%{IncludeDir.SharedStorage}"
		}

	filter "configurations:Debug or configurations:Debug-ASan"
		defines "SAT_DEBUG"
		runtime "Debug"
		symbols "on"

	filter "configurations:Release"
		defines "SAT_RELEASE"
		runtime "Release"
		optimize "on"
		symbols "on"

	filter "configurations:Dist"
		defines "SAT_DIST"
		runtime "Release"
		optimize "on"
		symbols "Off"

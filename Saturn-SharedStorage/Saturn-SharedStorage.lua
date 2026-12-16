project "Saturn-SharedStorage"
	location ""
	kind "SharedLib"
	language "C++"
	cppdialect "C++23"
	staticruntime "off"
	warnings "Default"
		
	targetdir ("../bin/" .. outputdir .. "/%{prj.name}")
	objdir ("../bin-int/" .. outputdir .. "/%{prj.name}")

	files
	{
		"src/**.h",
		"src/**.cpp"
	}

	includedirs
	{
		"src",
		"../Saturn/src",
		"%{IncludeDir.ImGui}",
		"%{IncludeDir.glm}",
		"%{IncludeDir.entt}",
		"%{IncludeDir.assimp}",
		"%{IncludeDir.glslc}",
		"%{IncludeDir.shaderc}",
		"%{IncludeDir.SPIRV_Cross}",
		"%{IncludeDir.vma}",
		"%{IncludeDir.yaml_cpp}",
		"%{IncludeDir.ImGuizmo}",
		"%{IncludeDir.ImguiNodeEditor}",
		"%{IncludeDir.ImSpinner}",
		"%{IncludeDir.Tracy}",
		"%{IncludeDir.MiniAudio}",
		"%{IncludeDir.Filewatch}",
		"%{IncludeDir.zlib}",
		"%{IncludeDir.PhysX}",
		"%{IncludeDir.PhysX}/pxshared",
		"%{IncludeDir.PhysX}/physx",
		"%{IncludeDir.KTX_Software}",
		"%{IncludeDir.Recast}",
		"%{IncludeDir.acl}",
		"%{IncludeDir.rtm}",
		"%{IncludeDir.freetype}",
		"%{IncludeDir.MSDF}",
		"%{IncludeDir.MSDFAG}",
	}

	filter "configurations:Debug-ASan"
		sanitize { "Address" }
	
	filter "system:windows or system:linux"
		systemversion "latest"
		
	filter "system:windows or system:linux or system:macosx"
		filter "configurations:Debug or configurations:Debug-ASan"
			runtime "Debug"
			symbols "on"
		
		filter "configurations:Release"
			runtime "Release"
			optimize "on"
		
		filter "configurations:Dist"
			runtime "Release"
			optimize "on"
			symbols "Off"
			kind "StaticLib"
			defines { "SATURN_SS_STATIC" }

	filter { "system:windows", "configurations:not Dist" }
		files
		{
			"Dist/Windows/Saturn-SharedStorage.rc",
		}

	filter { "system:windows", "configurations:Debug or configurations:Debug-ASan" }
		resdefines { "SAT_DEBUG" }

	filter "action:xcode4"
		externalincludedirs 
		{
			"src",
			"../Saturn/src",
			"%{IncludeDir.ImGui}",
			"%{IncludeDir.glm}",
			"%{IncludeDir.entt}",
			"%{IncludeDir.assimp}",
			"%{IncludeDir.glslc}",
			"%{IncludeDir.shaderc}",
			"%{IncludeDir.SPIRV_Cross}",
			"%{IncludeDir.vma}",
			"%{IncludeDir.yaml_cpp}",
			"%{IncludeDir.ImGuizmo}",
			"%{IncludeDir.ImguiNodeEditor}",
			"%{IncludeDir.ImSpinner}",
			"%{IncludeDir.Tracy}",
			"%{IncludeDir.MiniAudio}",
			"%{IncludeDir.Filewatch}",
			"%{IncludeDir.zlib}",
			"%{IncludeDir.PhysX}",
			"%{IncludeDir.PhysX}/pxshared",
			"%{IncludeDir.PhysX}/physx",
			"%{IncludeDir.KTX_Software}",
			"%{IncludeDir.Recast}",
			"%{IncludeDir.acl}",
			"%{IncludeDir.rtm}",
			"%{IncludeDir.freetype}",
			"%{IncludeDir.MSDF}",
			"%{IncludeDir.MSDFAG}",
		}

		xcodebuildsettings
		{
			["LD_DYLIB_INSTALL_NAME"] = "@rpath/libSaturn-SharedStorage.dylib",
		}

		-- XCode is retarded and doesn't support changing the output type
		-- based on the config so we have to do this hacky workaround.
		filter { "action:xcode4", "configurations:Dist" }
			xcodebuildsettings
			{
				["MACH_O_TYPE"] = "staticlib",
				["EXECUTABLE_PREFIX"] = "lib",
				["EXECUTABLE_EXTENSION"] = "a",
			}

/********************************************************************************************
*                                                                                           *
*                                                                                           *
*                                                                                           *
* MIT License                                                                               *
*                                                                                           *
* Copyright (c) 2020 - 2026 0xsmft https://0xsmft.dev                                       *
*                                                                                           *
* Permission is hereby granted, free of charge, to any person obtaining a copy              *
* of this software and associated documentation files (the "Software"), to deal             *
* in the Software without restriction, including without limitation the rights              *
* to use, copy, modify, merge, publish, distribute, sublicense, and/or sell                 *
* copies of the Software, and to permit persons to whom the Software is                     *
* furnished to do so, subject to the following conditions:                                  *
*                                                                                           *
* The above copyright notice and this permission notice shall be included in all            *
* copies or substantial portions of the Software.                                           *
*                                                                                           *
* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR                *
* IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,                  *
* FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE               *
* AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER                    *
* LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,             *
* OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE             *
* SOFTWARE.                                                                                 *
*********************************************************************************************
*/

#include "sppch.h"
#include "EditorAboutWindowContents.h"

#include "ImGuiAuxiliary.h"

#include "Saturn/Core/App.h"

#include <imgui.h>

namespace Saturn {

	void EditorAboutWindowContents::DrawContents()
	{
		ImGui::Text( "Saturn Engine " SAT_PLATFORM_ARCHITECTURE_NAME " %s (%s build)", Application::GetCurrentPlatformName(), Application::GetCurrentConfigName() );

		ImGui::Text( "Saturn Engine Version: %s (Internal Number: %i UBID: %s)", SAT_CURRENT_VERSION_STRING, kSaturnVersion, SAT_CURRENT_VERSION_BUILD_TAG );

		ImGui::Text( "Built on: %s %s", __DATE__, __TIME__ );

		ImGui::Separator();

		ImGui::Text( "All icons in the editor are provided by icons8 via https://icons8.com/\nUsing the Tanah Basah set (https://icons8.com/icons/authors/v03BjHji0KTr/tanah-basah)" );

		ImGui::Separator();

		if( Auxiliary::TreeNode( "Third Party libraries" ) )
		{
			ImGui::Text( "acl & rtm" );
			ImGui::Text( "assimp" );
			ImGui::Text( "CrashCatch" );
			ImGui::Text( "entt" );
			ImGui::Text( "filewatch" );
			ImGui::Text( "freetype" );
			ImGui::Text( "glm" );
			ImGui::Text( "imgui: %s (%d)", IMGUI_VERSION, IMGUI_VERSION_NUM );
			ImGui::Text( "imgui_node_editor" );
			ImGui::Text( "ImGuizmo" );
			ImGui::Text( "imspinner" );
			ImGui::Text( "ImTimeline" );
			ImGui::Text( "JoltPhysics" );
			ImGui::Text( "libzip" );
			ImGui::Text( "miniaudio" );
			ImGui::Text( "msdfgen" );
			ImGui::Text( "msdf-atlas-gen" );
			ImGui::Text( "nativefiledialog" );
			ImGui::Text( "Recast & detour" );
			ImGui::Text( "shaderc" );
			ImGui::Text( "spdlog" );
			ImGui::Text( "SPRIV-Cross" );
			ImGui::Text( "stb" );
			ImGui::Text( "steamworks" );
			ImGui::Text( "tracy" );
			ImGui::Text( "vma" );
			ImGui::Text( "yaml-cpp" );
			ImGui::Text( "zlib: Version 1.3.1, January 22nd, 2024" );

			Auxiliary::EndTreeNode();
		}

		ImGui::Separator();

		if( Auxiliary::TreeNode( "Past version numbers" ) )
		{
			ImGui::Text( "Saturn version 0.1.0 (%u)", kAlpha010VersionNum ); // March '24
			ImGui::Text( "Saturn version 0.1.1 (%u)", kAlpha011VersionNum ); // May '24
			ImGui::Text( "Saturn version 0.1.2 (%u)", kAlpha012VersionNum ); // July '24
			ImGui::Text( "Saturn version 0.1.3 (%u)", kAlpha013VersionNum ); // Sept '24
			ImGui::Text( "Saturn version 0.1.4 (%u)", kAlpha014VersionNum ); // Jan '25
			ImGui::Text( "Saturn version 0.2.0 (%u)", kAlpha020VersionNum ); // March '25
			ImGui::Text( "Saturn version 0.2.1 (%u)", kAlpha021VersionNum ); // May '25
			ImGui::Text( "Saturn version 0.2.2 (%u)", kAlpha022VersionNum ); // July '25
			ImGui::Text( "Saturn version 0.2.3 (%u)", kAlpha023VersionNum ); // Jan '26
			ImGui::Text( "Saturn version 0.2.4 (%u)", kAlpha024VersionNum ); // March '26
			ImGui::Text( "Saturn version 0.2.5 (%u)", kAlpha025VersionNum ); // May '26
			ImGui::Text( "Saturn version 0.2.6 (%u)", kAlpha026VersionNum ); // July '26
			ImGui::Text( "Saturn version 0.2.7 (%u)", kAlpha027VersionNum ); // Sept '26
			ImGui::Text( "Saturn version 1.0.0 (%u)", kRelease100VersionNum ); // Jan '27
			ImGui::Text( "Saturn version 1.0.1 (%u)", kRelease101VersionNum ); // Jan (post-release patch) '27

			Auxiliary::EndTreeNode();
		}
        
        ImGui::Separator();
        
        if( Auxiliary::TreeNode( "Extra debug information" ) )
        {
#if defined(SAT_COMPILER_MSVC)
            ImGui::Text( "Compiler: MSVC %d", _MSC_FULL_VER );
#elif defined(SAT_COMPILER_GCC)
            ImGui::Text( "Compiler: GCC" );
#elif defined(SAT_COMPILER_CLANG)
            ImGui::Text( "Compiler: Clang" );
#else
            ImGui::Text( "Compiler: Unknown" );
#endif
            
            ImGui::Text( "Platform friendly name: " SAT_PLATFORM_FRIENDLY_NAME );
            
            ImGui::Text( "Dynamic library file extension: " SAT_PLATFORM_DYNALIB_FILE_EXT );
            ImGui::Text( "Static library file extension: " SAT_PLATFORM_STLIB_FILE_EXT );
            ImGui::Text( "Executable file extension: " SAT_PLATFORM_EXE_FILE_EXT );
            ImGui::Text( "Special exe (.app bundles on macOS) extension: " SAT_PLATFORM_SPECIAL_EXE_FILE_EXT );
            
            ImGui::Text( "Vulkan surface name: " SAT_PLATFORM_VULKAN_SURFACE_NAME );
            
            ImGui::Text( "Binary folder name: " SAT_PLATFORM_BINARY_FOLDER );
            ImGui::Text( "CPU architecture name: " SAT_PLATFORM_ARCHITECTURE_NAME );
            
            const auto workingDir = std::filesystem::current_path();
            ImGui::Text( "Working directory: %s", workingDir.string().c_str() );
            
            Auxiliary::EndTreeNode();
        }
	}

}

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

#pragma once

//
// The contents of this file are only
// available on newer builds of Saturn.
// 
// The reason why this file is called
// "GameFrameworkNew" is because I
// didn't like the old API, but
// to avoid breaking all the old
// games this file is provided
// as a replacement.
//
#if SAT_CURRENT_VERSION >= SAT_VERSION_X_1_0_0_WIP

#include "Saturn/Core/Ruby/RubyEventType.h"

namespace Saturn {
	
	//
	// Helper static class for general
	// game framework functions.
	//
	class GameFramework
	{
	public:
		//////////////////////////////////////////////////////////////////////////
		// Application
		static Timestep GetTimestep();
		static float GetFPS();
		static float GetDeltaTimeSeconds() { return GetTimestep().Seconds(); }
		static void QuitApplication();

		//////////////////////////////////////////////////////////////////////////
		// Input
		[[nodiscard]] static bool IsMouseLocked();
		[[nodiscard]] static bool IsMouseButtonPressed( RubyMouseButton btn );
		[[nodiscard]] static bool IsKeyPressed( RubyKey key );
		static void ShowMouseCursor();
		static void ForceShowMouseCursor();
		static void HideMouseCursor();
		static glm::vec2 GetMousePosition();

		//////////////////////////////////////////////////////////////////////////
		// Audio
		static Ref<class Sound> RequestSound2D( AssetID id );
		static Ref<class Sound> PlaySound2D( AssetID id );
		static Ref<class Sound> PlaySoundAtLocation( AssetID id, const glm::vec3& rPosition, bool playNow = true );
		static Ref<class GraphSound> PlayGraphSound( AssetID id );
		static void FireAndForgetSound2D( AssetID id );

		//////////////////////////////////////////////////////////////////////////
		// Asset
		static Ref<class Asset> FindAsset( AssetID id );

		template<typename TAssetType>
		static Ref<TAssetType> GetAssetAs( AssetID id );
	};

	using FGameFramework = GameFramework;

}

#endif

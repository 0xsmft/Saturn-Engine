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
#include "GameFramework.h"

#include "Saturn/Core/App.h"
#include "Saturn/Core/Input.h"

#include "Saturn/Audio/AudioSystem.h"
#include "Saturn/Asset/AssetManager.h"
#include "Saturn/Scene/Scene.h"

#include "SharedGlobals.h"

#if SAT_CURRENT_VERSION >= SAT_VERSION_X_1_0_0_WIP
#include "GameFrameworkNew.h"
#endif

namespace Saturn {

	//////////////////////////////////////////////////////////////////////////
	// OLD API

	bool IptIsMouseLocked()
	{
		return Input::Get().GetCursorMode() == RubyCursorMode::Locked;
	}

	bool IptIsMouseButtonPressed( RubyMouseButton btn )
	{
		return Input::Get().MouseButtonPressed( btn );
	}

	bool IptIsKeyPressed( RubyKey key )
	{
		return Input::Get().KeyPressed( key );
	}

	void IptShowMouseCursor()
	{
		Input::Get().SetCursorMode( RubyCursorMode::Normal );
	}

	void IptForceShowMouseCursor()
	{
		Input::Get().SetCursorMode( RubyCursorMode::Normal, true );
	}

	void IptHideMouseCursor()
	{
		Input::Get().SetCursorMode( RubyCursorMode::Locked );
	}

	glm::vec2 IptGetMousePosition()
	{
		return Input::Get().MousePosition();
	}

	Ref<Sound> AsRequestSound2D( AssetID ID )
	{
		return AudioSystem::Get().RequestNewSound( ID, UUID(), false );
	}

	Ref<Sound> AsPlaySound2D( AssetID ID )
	{
		return AudioSystem::Get().RequestNewSound( ID, UUID() );
	}

	Ref<Sound> AsPlaySoundAtLocation( AssetID ID, const glm::vec3& rPosition, bool PlayNow /*= true */ )
	{
		return AudioSystem::Get().PlaySoundAtLocation( ID, UUID(), rPosition, PlayNow );
	}

	Ref<GraphSound> AsPlayGraphSound( AssetID ID )
	{
		return AudioSystem::Get().PlayGraphSound( ID, UUID() );
	}

	void AsFireAndForget( AssetID ID )
	{
		AudioSystem::Get().FireAndForget( ID );
	}

	Ref<Asset> AmFindAsset( AssetID ID )
	{
		return AssetManager::Get()->FindAsset( ID );
	}

	template<typename Ty>
	Ref<Ty> AmGetAsset( AssetID ID )
	{
		return AssetManager::Get()->GetAssetAs<Ty>( ID );
	}

	void RcCloseApplication()
	{
#if !defined(SAT_DIST)
		g_ActiveScene->OnRuntimeEnd();
#else
		Application::Get()->Close();
#endif
	}

	// ^^^ OLD API
	//////////////////////////////////////////////////////////////////////////

	//////////////////////////////////////////////////////////////////////////
	// New GameFramework vvvv

#if SAT_CURRENT_VERSION >= SAT_VERSION_X_1_0_0_WIP
	Timestep GameFramework::GetTimestep()
	{
		return Application::Get()->Time();
	}

	float GameFramework::GetFPS()
	{
		return Application::Get()->Framerate();
	}

	void GameFramework::QuitApplication()
	{
		RcCloseApplication();
	}

	bool GameFramework::IsMouseLocked()
	{
		return Input::Get().GetCursorMode() == RubyCursorMode::Locked;
	}

	bool GameFramework::IsMouseButtonPressed( RubyMouseButton btn )
	{
		return Input::Get().MouseButtonPressed( btn );
	}

	bool GameFramework::IsKeyPressed( RubyKey key )
	{
		return Input::Get().KeyPressed( key );
	}

	void GameFramework::ShowMouseCursor()
	{
		Input::Get().SetCursorMode( RubyCursorMode::Normal );
	}

	void GameFramework::ForceShowMouseCursor()
	{
		Input::Get().SetCursorMode( RubyCursorMode::Normal, true );
	}

	void GameFramework::HideMouseCursor()
	{
		Input::Get().SetCursorMode( RubyCursorMode::Locked );
	}

	glm::vec2 GameFramework::GetMousePosition()
	{
		return Input::Get().MousePosition();
	}

	Ref<class Sound> GameFramework::RequestSound2D( AssetID id )
	{
		return AudioSystem::Get().RequestNewSound( id, UUID(), false );
	}

	Ref<class Sound> GameFramework::PlaySound2D( AssetID id )
	{
		return AudioSystem::Get().RequestNewSound( id );
	}

	Ref<class Sound> GameFramework::PlaySoundAtLocation( AssetID id, const glm::vec3& rPosition, bool playNow /*= true */ )
	{
		return AudioSystem::Get().PlaySoundAtLocation( id, UUID(), rPosition, playNow );
	}

	Ref<class GraphSound> GameFramework::PlayGraphSound( AssetID id )
	{
		return AudioSystem::Get().PlayGraphSound( id );
	}

	void GameFramework::FireAndForgetSound2D( AssetID id )
	{
		return AudioSystem::Get().FireAndForget( id );
	}

	Ref<Asset> GameFramework::FindAsset( AssetID id )
	{
		return AssetManager::Get()->FindAsset( id );
	}

	template<typename TAssetType>
	Ref<TAssetType> GameFramework::GetAssetAs( AssetID id )
	{
		return AssetManager::Get()->GetAssetAs<TAssetType>( id );
	}
#endif

	//////////////////////////////////////////////////////////////////////////

}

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
#include "RuntimeLayer.h"

#include "Saturn/Project/Project.h"

#include "Saturn/Core/VirtualFS.h"
#include "Saturn/Core/Ruby/RubyWindow.h"

#include "Saturn/Serialisation/AssetBundle.h"

#include "Saturn/GameFramework/Core/GameModule.h"

#include "Saturn/Alura/AluraCanvas.h"
#include "Saturn/Alura/AluraLayer.h"

#include "Saturn/Vulkan/AluraRenderer.h"
#include "Saturn/Vulkan/SceneRenderer.h"

#include "Saturn/Core/Renderer/RenderThread.h"

#include "Saturn/Asset/AssetManager.h"

#if defined(SAT_DIST)
#include "Saturn/GameFramework/Core/SClassDistReference.h"
#endif

#include "Saturn/PackagedResources/BuiltinResourceManager.h"

#include "Saturn/Serialisation/YAML/SceneRendererTieringSerialiser.h"

namespace Saturn {

	RuntimeLayer::RuntimeLayer()
		: m_RuntimeScene( Ref<Scene>::Create( SceneType::Runtime ) )
	{
		Scene::SetActiveScene( m_RuntimeScene.Get() );

		// Init Physics
		m_PhysicsFoundation.Init();

		VirtualFS::Get().MountBase( Project::GetActiveConfig().Name, Project::GetActiveProject()->GetRootDir() );

		Application::Get()->GetWindow()->ChangeTitle( Project::GetActiveConfig().Name );

		// Load built in resource manager.
		m_BuiltinResourceManager = Ref<BuiltinResourceManager>::Create();

		// Load Asset bundle.
		if( const auto result = AssetBundle::ReadBundle(); result != AssetBundleResult::Success )
		{
			const std::string errMsg = std::format( "Asset Bundle could not be read. Error code: {0}", result );
			SAT_CORE_VERIFY( false, errMsg );
		}

		// "Load" the Game Module
		m_GameModule = std::make_unique<class GameModule>();

		// Try load the tiering settings.
		const auto tieringOpt = SceneRendererTieringSerialiser::Deserialise();
		if( tieringOpt.has_value() )
		{
			m_UserTieringOptions = *tieringOpt;
		}

		SceneRendererSpecification spec{
			.Width = Application::Get()->GetWindow()->GetWidth(),
			.Height = Application::Get()->GetWindow()->GetHeight(),
			.Tiering = m_UserTieringOptions,
			.AOTechnique = AOTechnique::GTAO,
			.Flags = SceneRendererFlag_MasterInstance | SceneRendererFlag_SwapchainTarget,
			.TargetScene = m_RuntimeScene };

		m_SceneRenderer = Ref<SceneRenderer>::Create( spec );

#if defined(SAT_DIST)
		SClassDistReferencer::Reference();
#endif

		// Create online API but not init it yet.
		m_OnlineAPI = OnlineAPI::CreateOnlineSystemAPI( Project::GetActiveProject()->GetOnlineAPIType() );

		m_AluraLayer = std::make_shared<AluraLayer>();
		Application::Get()->PushLayer( m_AluraLayer.get() );
	}

	void RuntimeLayer::OnAttach()
	{
		// Create canvas
		AluraCanvasSpecification canvasSpecification{};
		canvasSpecification.Size = glm::vec2{ Application::Get()->GetWindow()->GetWidth(), Application::Get()->GetWindow()->GetHeight() };
		canvasSpecification.Position = glm::vec2{ 0.0f };
		canvasSpecification.MasterFontAssetID = Project::GetActiveProject()->GetDefaultFontAsset();
		canvasSpecification.LocalisationTableAssetID = Project::GetActiveProject()->GetDefaultLocTableAsset();

		if( g_AluraCanvas ) 
		{
			delete g_AluraCanvas;
			g_AluraCanvas = nullptr;
		}

		g_AluraCanvas = new AluraCanvas( canvasSpecification );
		g_AluraCanvas->SetContext( m_SceneRenderer->GetAluraRenderer() );

		OpenFile( Project::GetActiveProject()->GetConfig().StartupSceneID );

		if( m_OnlineAPI )
			m_OnlineAPI->Initialise();

		SAT_CORE_VERIFY( m_RuntimeScene->OnRuntimeStart(), "Initial runtime request failed!" );
	}

	void RuntimeLayer::OnDetach()
	{
		SceneRendererTieringSerialiser::Serialise( m_UserTieringOptions );

		if( g_AluraCanvas ) 
		{
			delete g_AluraCanvas;
			g_AluraCanvas = nullptr;
		}

		if( m_OnlineAPI )
		{
			m_OnlineAPI->Terminate();
		}

		m_BuiltinResourceManager.Reset();
	}

	RuntimeLayer::~RuntimeLayer()
	{
		Application::Get()->PopLayer( m_AluraLayer.get() );
		m_AluraLayer.reset();

		m_RuntimeScene->OnRuntimeEnd();
		m_RuntimeScene = nullptr;

		m_SceneRenderer = nullptr;
	}

	void RuntimeLayer::OpenFile( AssetID id )
	{
		const Ref<Asset> asset = AssetManager::Get()->FindAsset( id );

		Ref<Scene> newScene = Ref<Scene>::Create( SceneType::Runtime );
		newScene->Path = asset->Path;

		Scene::SetActiveScene( newScene.Get() );
		
		newScene->DeserialiseData();

		m_RuntimeScene = nullptr;
		m_RuntimeScene = newScene;

		m_RuntimeScene->Name = asset->Name;
		m_RuntimeScene->Path = asset->Path;
		m_RuntimeScene->ID = asset->ID;
		m_RuntimeScene->Type = asset->Type;

		Scene::SetActiveScene( m_RuntimeScene.Get() );

		newScene = nullptr;

		m_SceneRenderer->SetCurrentScene( m_RuntimeScene.Get() );
	}

	void RuntimeLayer::OpenFileInRuntime( AssetID id )
	{
		Ref<Scene> newlyLoadedScene = Ref<Scene>::Create( SceneType::Runtime );
		Scene::SetActiveScene( newlyLoadedScene.Get() );

		g_AluraCanvas->OnSceneChange();
		m_AluraLayer->RelinquishControl();

		const Ref<Asset> asset = AssetManager::Get()->FindAsset( id );

		newlyLoadedScene->Name = asset->Name;
		newlyLoadedScene->Path = asset->Path;
		newlyLoadedScene->ID = asset->ID;
		newlyLoadedScene->Type = asset->Type;
		
		newlyLoadedScene->DeserialiseData();

		// If we fail to start runtime, do not change into the new scene
		// instead keep the current scene active.
		if( !newlyLoadedScene->OnRuntimeStart() )
		{
			newlyLoadedScene->OnRuntimeEnd();
			newlyLoadedScene = nullptr;
		}
		// Otherwise, end runtime of current scene.
		else
		{
			m_RuntimeScene->OnRuntimeEnd();
			m_RuntimeScene = nullptr;
	
			m_RuntimeScene = newlyLoadedScene;

			// Context switch.
			Scene::SetActiveScene( m_RuntimeScene.Get() );
			m_SceneRenderer->SetCurrentScene( m_RuntimeScene.Get() );
		}
	}

	void RuntimeLayer::HandleSceneTravel( SceneTravelEvent& rEvent )
	{
		AssetID destinationID = rEvent.GetID();
		Ref<Asset> sceneAsset = AssetManager::Get()->FindAsset( destinationID );

		if( !sceneAsset )
		{
			SAT_CORE_ERROR( "Failed to travel as {0} is not a valid scene ID", destinationID );
			SAT_CORE_VERIFY( false, "Failed to travel scene ID is not valid or not found in AssetRegistry" );
		}
		
		OpenFileInRuntime( destinationID );
	}

	void RuntimeLayer::OnUpdate( Timestep time )
	{
		if( g_AluraCanvas )
		{
            auto* pWindow = Application::Get()->GetWindow();
            
			const RubyIVec2 windowPos = pWindow->GetPosition();
			g_AluraCanvas->SetPosition( { ( float ) windowPos.x, ( float ) windowPos.y } );
			
			const RubyIVec2 windowSize = pWindow->GetSize();
			if( windowSize.x > 0 && windowSize.y > 0 )
				g_AluraCanvas->SetMouseScale( g_AluraCanvas->GetSize() / glm::vec2( windowSize.x, windowSize.y ) );
		}

		m_SceneRenderer->PreRender();

		m_RuntimeScene->OnUpdate( time );
		m_RuntimeScene->OnRenderRuntime( time, m_SceneRenderer );

		// Online subsystem update...
		if( m_OnlineAPI )
			m_OnlineAPI->Tick();

		m_AssetManager.Tick( time );

		RenderThread::Get().Queue( [ = ]()
		{
			m_SceneRenderer->RenderScene();
		} );
	}

	void RuntimeLayer::OnEvent( Event& rEvent )
	{
		if( rEvent.Type == EventType::Resize )
			OnWindowResize( ( RubyWindowResizeEvent& ) rEvent );

		m_RuntimeScene->OnEvent( rEvent );

		if( g_AluraCanvas )
		{
			g_AluraCanvas->HandleDrawerEvents( rEvent );
		}

		switch( rEvent.Type )
		{
			default: break;
			case EventType::SceneTravel:
			{
				HandleSceneTravel( ( SceneTravelEvent& ) rEvent );
			} break;

			case EventType::KeyPressed:
			{
				RubyKeyEvent& rKeyEvent = ( RubyKeyEvent& ) rEvent;

				switch( rKeyEvent.GetKeycode() )
				{
					case RubyKey_F6:
					{
						m_RuntimeScene->ShowOrHideAluraRtDebug();
					} break;

					default:
						break;
				}
			} break;
		}
	}

	void RuntimeLayer::OnWindowResize( RubyWindowResizeEvent& e )
	{
		const auto width = e.GetWidth(), height = e.GetHeight();

		if( width == 0 && height == 0 )
			return;

		m_SceneRenderer->SetViewportSize( width, height );

		if( g_AluraCanvas )
			g_AluraCanvas->SetSize( { width, height } );
	}

}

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

#include "RuntimeEvents.h"

#include "Saturn/Core/Layer.h"
#include "Saturn/Scene/Scene.h"
#include "Saturn/Vulkan/Renderer2D.h"
#include "Saturn/Vulkan/SceneRenderer.h"

#include "Saturn/Online/OnlineAPI.h"

#include "Saturn/Physics/PhysicsFoundation.h"
#include "Saturn/Asset/AssetManager.h"

namespace Saturn {

	class GameModule;
	class AluraLayer;

	class RuntimeLayer : public Layer
	{
	public:
		RuntimeLayer();
		virtual ~RuntimeLayer();

		void OnUpdate( Timestep time ) override;
		void OnEvent( Event& rEvent ) override;
		
		void OnAttach() override;
		void OnDetach() override;

	private:
		void OnWindowResize( RubyWindowResizeEvent& e );
		void HandleSceneTravel( SceneTravelEvent& rEvent );

		void OpenFile( AssetID id );
		void OpenFileInRuntime( AssetID id );

	private:
		std::unique_ptr<class GameModule> m_GameModule;
		std::shared_ptr<AluraLayer> m_AluraLayer;
		Ref<Scene> m_RuntimeScene;
		Ref<SceneRenderer> m_SceneRenderer;
		Ref<OnlineAPI> m_OnlineAPI;
		Ref<class BuiltinResourceManager> m_BuiltinResourceManager;
		SceneRendererTiering m_UserTieringOptions{};

		PhysicsFoundation m_PhysicsFoundation;
		AssetManager m_AssetManager;
	};
}

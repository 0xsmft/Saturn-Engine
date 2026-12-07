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

#include "Base.h"

#include "Ruby/RubyEvent.h"

#include "Layer.h"
#include "Input.h"

#include "SingletonStorage.h"

#include <functional>
#include <thread>
#include <mutex>

namespace Saturn {

	enum ApplicationFlags_
	{
		ApplicationFlag_UIOnly = BIT( 0 ),

		// This flag is controlled by the layer!
		ApplicationFlag_CreateSceneRenderer_DEPRECATED = BIT( 1 ),
		
		// Game thread no longer exists.
		ApplicationFlag_UseGameThread_DEPRECATED = BIT( 2 ),

		ApplicationFlag_Titlebar = BIT( 3 ),

		ApplicationFlag_UseVFS = BIT( 4 )
	};

	// enum ApplicationFlags_
	typedef int ApplicationFlags;

	enum class ApplicationConfigKind
	{
		// Development Configuration
		Debug, 
		// Development Configuration
		Release, 
		// Distribution Configuration
		Dist 
	};

	struct ApplicationSpecification
	{
		ApplicationFlags Flags = 0x7FFFFFFF;

		bool Titlebar = false;
		
		uint32_t WindowWidth = 0;
		uint32_t WindowHeight = 0;
		RubyStyle WindowStyle = RubyStyle::Borderless;
	};

	class SceneRenderer;
	class VulkanContext;
	class Log;
	class RubyWindow;

	class Application : public RubyEventTarget
	{
	private:
		Application( const Application& rOther );
		Application& operator=( Application&& );
		Application& operator=( const Application& );

	public:
		static inline Application* Get() { return SingletonStorage::GetSingleton<Application>(); }
	public:
		Application( const ApplicationSpecification& spec );
		virtual ~Application();

		bool Running() const { return m_Running; }

		void Run();
		void Close();

		virtual void OnInit() {}
		virtual void OnShutdown() {}
	
	public:
		Timestep Time() const { return m_Timestep; }
		float Framerate() const { return m_Framerate; }

		// Calls the OS to show an open file dialog.
		// NB: For multiple files please use OpenMultipleFiles
		// @param rFilter Must be "Desc1|txt" with "|" being a seperator
		std::filesystem::path OpenFile( const std::string& rFilter ) const;

		// Calls the OS to show an open file dialog allowing the user to select more than one file.
		// @param rFilter Must be "Desc1|txt" with "|" being a seperator
		std::vector<std::filesystem::path> OpenMultipleFiles( const std::string& rFilter ) const;

		// Calls the OS to show a save file dialog.
		// @param rFilter Must be "Desc1|txt" with "|" being a seperator
		std::filesystem::path SaveFile( const std::string& pFilter ) const;

		// Calls the OS to open its native file explorer app.
		// @param rPath Path to open to
		// @param select Should the application select the file or not, default is false
		void OpenNativeFileExplorer( const std::filesystem::path& rPath, bool select = false );

		std::filesystem::path OpenFolder() const;

		ApplicationSpecification& GetSpecification() { return m_Specification; }

		// Push a layer onto the application layer stack.
		// When a layer is pushed the application does NOT
		// take ownership of the layer,
		// you must call PopLayer before the application
		// quits, failure to do so will result in an
		// assert.
		void PushLayer( Layer* pLayer );

		// Pop a layer.
		// The layer will NOT be deleted (freed)
		// you must do that yourself because the application
		// doesn't own layers.
		//
		// Calling pop layer while the application is updating 
		// layers will result in a crash. If you want to pop
		// a layer during the update phase, use 
		// OnRequestRemoveApplicationLayer event.
		void PopLayer( Layer* pLayer );

		RubyWindow* GetWindow() const { return m_Window; }

		void SubmitOnMainThread( std::function<void()>&& rrFunction )
		{
			m_MainThreadQueue.push_back( std::move( rrFunction ) );
		}

		std::filesystem::path& GetRootContentDir() { return RootContentPath; }
		const std::filesystem::path& GetRootContentDir() const { return RootContentPath; }

		constexpr bool HasFlag( ApplicationFlags flag ) const
		{
			return ( m_Specification.Flags & ( uint32_t ) flag ) != 0;
		}

		//
		// Get app data folder (or an OS equiv)
		// 
		// @param folderName - the name of the folder
		// that should be appended to the app data folder.
		// By default it's "Saturn".
		// 
		// E.g. on windows calling GetAppDataFolder()
		// with no arguments would result in:
		// 
		// C:\Users\usr\AppData\Roaming\Saturn
		// 
		// On Linux:
		// 
		// ~/.config/Saturn
		// 
		// On macOS:
		// 
		// ~/Library/Application Support/Saturn
		//
		std::filesystem::path GetAppDataFolder( const std::string& rFolderName = "Saturn" ) const;

		//
		// Get the users documents folder (or an OS equiv)
		// 
		// @param folderName - the name of the folder
		// that should be appended to the app data folder.
		// By default it's "Saturn".
		// 
		// E.g. on windows calling GetAppDataFolder()
		// with no arguments would result in:
		// 
		// C:\Users\usr\Documents\Saturn
		// 
		// On Linux & macOS:
		// 
		// ~/Documents/Saturn
		//
		std::filesystem::path GetUserDocumentsFolder( const std::string& rFolderName = "Saturn" ) const;

		std::thread::id GetMainThreadID() const { return m_MainThreadID; }

		void SuspendMainThreadCV();
		void ResumeMainThreadCV();

#if !defined(SAT_DIST)
		void LoadFonts();
#endif

	public:
		static const char* GetCurrentPlatformName();
		static const char* GetCurrentConfigName();
		static const char* GetCurrentPlatformBinaryName();
		static ApplicationConfigKind GetCurrentConfigKind();

	public:
		//////////////////////////////////////////////////////////////////////////
		// Events, public
		// NOTE: When DispatchImmediately is true, it is not thread safe, you have to make sure that whatever even is dispatched does not cause any issues!
		template<typename EventT, bool DispatchImmediately = false, typename... Args>
		void DispatchEvent( Args&&... rrArgs ) 
		{
//			static_assert( std::is_convertible<EventT, Event> && EventT::GetStaticCategory() == EC_Ruby );

			if constexpr( DispatchImmediately )
			{
				EventT event( std::forward<Args>( rrArgs )... );
				OnCustomEvent( event );
			}
			else
			{
				// Add To Queue.
				// This has a potential for UB, need a better way...
				std::unique_lock<std::mutex> lock( m_Mutex, std::try_to_lock );

				std::shared_ptr event = std::make_shared<EventT>( std::forward<Args>( rrArgs )... );
				m_DeferredEventQueue.push( event );
			}
		}

	protected:
		//////////////////////////////////////////////////////////////////////////
		// Internal! Called by Ruby, we know that any event that is passed in here is a Window Event
		// Private
		virtual bool OnEvent( Event& rEvent ) override;

		//////////////////////////////////////////////////////////////////////////
		// This is different to OnEvent as this only handles events that were deferred by us and not the Window
		void OnCustomEvent( Event& rEvent );

	private:
		void ProcessAllEvents();
		void OnWindowResize( RubyWindowResizeEvent& e );
		
		void BuildRenderCommands();
		void InitCrashReporter();
		void FigureOutWorkingDir();
		void InitWindow();
		void InitGraphics();

	private:
		std::queue<std::shared_ptr<Event>> m_DeferredEventQueue;

		// Concurrency (threading)
		std::mutex m_Mutex;
		std::condition_variable m_BlockCV;

	protected:
		// The path where the default content is. Path is absolute.
		std::filesystem::path RootContentPath;

	private:
		std::vector<Layer*> m_Layers;
		std::vector<std::function<void()>> m_MainThreadQueue;

		ApplicationSpecification m_Specification;
		
#if !defined(SAT_DIST)
		ImGuiLayer* m_ImGuiLayer = nullptr;
#endif

		// TODO: This is not great at all, we ideally want the parent layer to own the Vulkan Context and not the main Application class
		VulkanContext* m_VulkanContext = nullptr;

	protected:
		RubyWindow* m_Window = nullptr;

	private:
		bool m_Running = true;

		float m_Framerate = 0.0f;
		float m_LastFrameTime = 0.0f;
		Timestep m_Timestep;

		// Concurrency (threading)
		std::thread::id m_MainThreadID;
	};

	Application* CreateApplication( int argc, char** argv );
}

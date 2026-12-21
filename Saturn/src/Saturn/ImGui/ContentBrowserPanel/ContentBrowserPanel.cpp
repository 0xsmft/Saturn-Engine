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
#include "ContentBrowserPanel.h"

#include "Saturn/ImGui/ImGuiAuxiliary.h"
#include "Saturn/ImGui/AssetImportPopups.h"
#include "Saturn/ImGui/AssetCreationPopups.h"
#include "Saturn/ImGui/EditorIcons.h"
#include "Saturn/ImGui/UndoRedo/GlobalUndoRedoGroup.h"

#include "Saturn/Asset/MaterialAsset.h"
#include "Saturn/Physics/PhysicsMaterialAsset.h"
#include "Saturn/Physics/PhysicsSurfaceRegistryAsset.h"
#include "Saturn/Asset/Prefab.h"
#include "Saturn/Asset/AssetManager.h"
#include "Saturn/Asset/ShaderAsset.h"
#include "Saturn/Asset/AssetExtensions.h"
#include "Saturn/GameFramework/CameraShake/CameraShakeDescriptorAsset.h"
#include "Saturn/Asset/ShaderAsset.h"
#include "Saturn/AI/BehaviourTree/BlackboardSpecificationAsset.h"
#include "Saturn/Alura/AluraStylingProfile.h"
#include "Saturn/Audio/SoundGraph/SoundGraph.h"
#include "Saturn/AI/BehaviourTree/AssetViewer/Nodes/BehaviourTreeNodeBase.h"
#include "Saturn/AI/BehaviourTree/AssetViewer/BehaviourTreeNodeEditor.h"
#include "Saturn/Animation/AssetViewer/Graph/Animation/AnimGraph.h"
#include "Saturn/LocText/Asset/LocalisationTableAsset.h"

#include "Saturn/Serialisation/YAML/AssetSerialisers.h"
#include "Saturn/Serialisation/YAML/SceneSerialiser.h"
#include "Saturn/Serialisation/YAML/AssetManagerSerialiser.h"

#include "Saturn/Core/App.h"

#include "Saturn/Project/Project.h"
#include "Saturn/Project/Premake.h"

#include "Saturn/Vulkan/Mesh.h"

#include "Saturn/GameFramework/Core/ClassTemplateFileHelper.h"
#include "Saturn/GameFramework/Core/ClassMetadataHandler.h"
#include "Saturn/GameFramework/Character.h"

#include "Saturn/ImGui/EditorEvents.h"

#include "ContentBrowserThumbnailCache.h"

#include <imgui_internal.h>

namespace Saturn {

	static inline ImVec2 operator+( const ImVec2& lhs, const ImVec2& rhs ) { return ImVec2( lhs.x + rhs.x, lhs.y + rhs.y ); }
	static inline ImVec2 operator-( const ImVec2& lhs, const ImVec2& rhs ) { return ImVec2( lhs.x - rhs.x, lhs.y - rhs.y ); }
	static inline ImVec2 operator*( const ImVec2& lhs, float rhs ) { return ImVec2( lhs.x * rhs, lhs.y * rhs ); }

	static std::mutex s_UpdateFilesMutex;

	ContentBrowserPanel::ContentBrowserPanel()
		: ImGuiWindow()
	{
		Init();
		ContentBrowserThumbnailCache::Get().Init();
	}

	ContentBrowserPanel::ContentBrowserPanel( const std::string& rName )
		: ImGuiWindow( rName )
	{
		Init();
	}

	void ContentBrowserPanel::Init()
	{
		m_BackIcon = Ref<Texture2D>::Create( "content/textures/editor/Left.png", AddressingMode::Repeat );
		m_ForwardIcon = Ref<Texture2D>::Create( "content/textures/editor/Right.png", AddressingMode::Repeat );
	}

	ContentBrowserPanel::~ContentBrowserPanel()
	{
		ContentBrowserThumbnailCache::Get().Terminate();
	}

	void ContentBrowserPanel::DrawTopBar()
	{
		// Back button.
		if( m_CurrentPath != m_CurrentViewModeDirectory )
		{
			if( Auxiliary::ImageButton( m_BackIcon, { 24.0f, 24.0f } ) )
			{
				ChangeDirectoryAndAddQuickAction( m_CurrentPath.parent_path() );
			}
		}
		else
		{
			ImGui::PushItemFlag( ImGuiItemFlags_Disabled, true );
			ImGui::PushStyleVar( ImGuiStyleVar_Alpha, 0.5f );
			Auxiliary::ImageButton( m_BackIcon, { 24.0f, 24.0f } );
			ImGui::PopStyleVar( 1 );
			ImGui::PopItemFlag();
		}

		ImGui::SameLine();

		// Forward button.
		if( !m_FirstFolder.empty() || std::filesystem::exists( m_FirstFolder ) )
		{
			if( Auxiliary::ImageButton( m_ForwardIcon, { 24.0f, 24.0f } ) )
			{
				ChangeDirectoryAndAddQuickAction( m_CurrentPath / m_FirstFolder );
			}
		}
		else
		{
			ImGui::PushItemFlag( ImGuiItemFlags_Disabled, true );
			ImGui::PushStyleVar( ImGuiStyleVar_Alpha, 0.5f );
			Auxiliary::ImageButton( m_ForwardIcon, { 24.0f, 24.0f } );
			ImGui::PopStyleVar( 1 );
			ImGui::PopItemFlag();
		}

		ImGui::PushStyleColor( ImGuiCol_Button, ImVec4( 0.0f, 0.0f, 0.0f, 0.0f ) );
		ImGui::PushStyleColor( ImGuiCol_ButtonHovered, ImVec4( 0.3f, 0.3f, 0.3f, 0.35f ) );

		ImGui::SameLine();

		uint64_t i = 0llu;
		for( const auto& rFolder : m_CurrentPath )
		{
			const char* pName = m_ViewMode == CBViewMode::Assets ? "Assets" : "Source";

			if( i == 0 && rFolder != pName )
				continue;

			++i;

			if( rFolder != pName )
			{
				ImGui::Text( "/" );
			}

			ImGui::SameLine();

			const std::string filename = rFolder.string();

			const float size = ImGui::CalcTextSize( filename.c_str() ).x;
			ImGui::Selectable( filename.c_str(), false, 0, ImVec2( size, 22.0f ) );

			if( ImGui::BeginDragDropTarget() )
			{
				// Item to item moving
				auto* pData = ImGui::AcceptDragDropPayload( "CB_ITEM_MOV_XX", ImGuiDragDropFlags_None );
				if( pData && pData->Data )
				{
					ContentBrowserItem* pSrc = *( ContentBrowserItem** ) pData->Data;

					auto pathDraggedTo = m_CurrentPath;
					for( size_t j = 0; j < i; ++j )
					{
						pathDraggedTo = pathDraggedTo.parent_path();
					}

					if( std::filesystem::exists( pathDraggedTo ) )
						MoveItemToFolder( pSrc, pathDraggedTo );
				}

				ImGui::EndDragDropTarget();
			}

			ImGui::SameLine();
		}

		ImGui::PopStyleColor( 2 );
	}

	void ContentBrowserPanel::SortFiles()
	{
		if( m_FilesNeedSorting )
		{
			auto Fn = []( Ref<ContentBrowserItem>& a, Ref<ContentBrowserItem>& b ) -> bool
			{
				if( a->IsDirectory() && !b->IsDirectory() )
					return true; // sort first if a is directory.
				else if( !a->IsDirectory() && b->IsDirectory() )
					return false;
				else
					return a->Filename() < b->Filename();
			};

			std::sort( m_Files.begin(), m_Files.end(), Fn );
			m_FilesNeedSorting = false;
		}
	}

	Ref<ContentBrowserItem> ContentBrowserPanel::FindItem( const std::filesystem::path& rPath )
	{
		const auto Itr = std::find_if( m_Files.begin(), m_Files.end(), [ rPath ]( auto& rItem ) { return rItem->Path() == rPath; } );

		if( Itr != m_Files.end() )
			return *Itr;

		return nullptr;
	}

	void ContentBrowserPanel::FindAndRenameItem( const std::filesystem::path& rName )
	{
		const auto Itr = std::find_if( m_Files.begin(), m_Files.end(),
			[ rName ]( auto& rItem )
		{
			return rItem->Filename() == rName;
		} );

		if( Itr != m_Files.end() )
			return ( *Itr )->Rename();
	}

	uint32_t ContentBrowserPanel::GetFilenameCount( const std::string& rName, bool directoriesOnly )
	{
		uint32_t count = 0;

		for( const auto& rEntry : std::filesystem::directory_iterator( m_CurrentPath ) )
		{
			if( directoriesOnly && !rEntry.is_directory() )
				continue;

			const std::string filename = rEntry.path().filename().string();
			if( filename.find( rName ) != std::string::npos )
				++count;
		}

		return count;
	}

	void ContentBrowserPanel::AddSelected( Ref<ContentBrowserItem> item )
	{
		item->Select();
		m_SelectedItems.push_back( item );
	}

	void ContentBrowserPanel::ClearSelection()
	{
		for( auto&& rrItem : m_SelectedItems )
		{
			rrItem->Deselect();
		}

		m_SelectedItems.clear();
	}

	void ContentBrowserPanel::DrawFolderTree( const std::filesystem::path& rPath )
	{
		for( const auto& entry : std::filesystem::directory_iterator( rPath ) )
		{
			if( !entry.is_directory() )
				continue;

			const std::filesystem::path& entryPath = entry.path();
			const std::string entryName = entryPath.filename().string();

			ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow;

			// I don't know what happens when we open a folder that is two subfolders down the folder tree will display the assets folder.
			if( m_CurrentPath == entryPath )
				flags |= ImGuiTreeNodeFlags_DefaultOpen;

			if( ImGui::TreeNodeEx( entryName.c_str(), flags ) )
			{
				DrawFolderTree( entryPath );

				ImGui::TreePop();
			}

			if( ImGui::BeginDragDropTarget() )
			{
				auto* pData = ImGui::AcceptDragDropPayload( "CB_ITEM_MOVE", ImGuiDragDropFlags_None );
				if( false )
				{
					// TODO: Change this to some sort of universal ID and NOT a filesystem directory entry.
					// very bad!
					std::filesystem::directory_entry& entry = *( std::filesystem::directory_entry* ) pData->Data;

					std::filesystem::path srcPath = entry.path();
					std::filesystem::path dstPath = entryPath / srcPath.filename();

					std::filesystem::path assetPath = std::filesystem::relative( srcPath, Project::GetActiveProject()->GetRootDir() );

					std::filesystem::copy_file( entry, dstPath );
					std::filesystem::remove( entry );

					// Find and update the asset that is linked to this path.
					Ref<Asset> target = AssetManager::Get()->FindAsset( assetPath );
					target->SetAbsolutePath( dstPath );

					AssetManager::Get()->Save();

					ClearSelection();
					UpdateFiles( true );
				}
			}

			if( ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked( ImGuiMouseButton_Left ) )
			{
				// TODO: Think about this...

				auto path = std::filesystem::relative( entry.path(), m_CurrentViewModeDirectory );
				auto newPath = m_RootPath / path;

				AddQuickAction( m_CurrentPath, newPath );

				m_CurrentPath = newPath;
				m_ChangeDirectory = true;
			}
		}
	}

	void ContentBrowserPanel::DrawAssetsFolderTree()
	{
		DrawFolderTree( m_CurrentViewModeDirectory );
	}

	void ContentBrowserPanel::DrawScriptsFolderTree()
	{
		DrawFolderTree( m_ScriptPath );
	}

	void ContentBrowserPanel::DrawRootFolder( CBViewMode type, bool open/* = false*/ )
	{
		switch( type )
		{
			case CBViewMode::Assets:
			{
				ImGui::PushID( "PrjAssets" );

				bool opened = ImGui::TreeNodeEx( "Assets##PrjAssets", ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_DefaultOpen );

				if( ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked( ImGuiMouseButton_Left ) )
				{
					ClearSelection();

					// Switch and set path to the game content.
					m_ViewMode = CBViewMode::Assets;
					ResetPath( Project::GetActiveProject()->GetRootDir() );
				}

				if( opened )
				{
					DrawAssetsFolderTree();

					ImGui::TreePop();
				}

				ImGui::PopID();
			} break;

			case CBViewMode::Scripts:
			{
				ImGui::PushID( "PrjScripts" );

				bool opened = ImGui::TreeNodeEx( "Source##PrjScripts", ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_DefaultOpen );

				if( ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked( ImGuiMouseButton_Left ) )
				{
					ClearSelection();

					// Switch and set path to the game source.
					m_ViewMode = CBViewMode::Scripts;
					ResetPath( Project::GetActiveProject()->GetRootDir() );
				}

				if( opened )
				{
					DrawScriptsFolderTree();

					ImGui::TreePop();
				}

				ImGui::PopID();
			} break;

			default:
				break;
		}
	}

	void ContentBrowserPanel::DrawAssetOpenRenamePopup()
	{
		/* May not be needed at this point in time.
		*
		if( m_OpenRenameAssetOpenPopup )
			ImGui::OpenPopup( "Close Asset Viewers##ClsAv" );

		ImGui::SetNextWindowSize( { 350.0F, 0.0F } );
		if( ImGui::BeginPopupModal( "Close Asset Viewers##ClsAv", &m_OpenRenameAssetOpenPopup, ImGuiWindowFlags_NoSavedSettings ) )
		{
			ImGui::Text( "In order to rename this Asset you'll need to close the Asset Viewer." );

			ImGui::BeginHorizontal( "##clsavoptions" );

			if( ImGui::Button( "Close and save" ) )
			{
			}

			if( ImGui::Button( "Close without saving" ) )
			{
			}

			if( ImGui::Button( "Cancel" ) )
			{
				m_OpenRenameAssetOpenPopup = false;
				ImGui::CloseCurrentPopup();
			}

			ImGui::EndHorizontal();

			ImGui::EndPopup();
		}
		*/
	}

	void ContentBrowserPanel::DrawBaseContextMenu()
	{
		// SELECTED ITEMS ACTIONS (FOR FOLDERS AND ASSETS)
		if( m_SelectedItems.size() )
		{
			// Common Actions, for every type, we only want to rename the first item.
			if( ImGui::MenuItem( "Rename" ) )
			{
				m_SelectedItems[ 0 ]->Rename();
			}

			// Folder Actions
			if( m_SelectedItems[ 0 ]->IsDirectory() )
			{
				if( ImGui::MenuItem( "Show In Explorer" ) )
				{
					Application::Get()->OpenNativeFileExplorer( m_SelectedItems[ 0 ]->Path() );
				}

				if( ImGui::MenuItem( "Copy Path" ) )
				{
					const std::string text = m_SelectedItems[ 0 ]->Path().string();
					ImGui::SetClipboardText( text.c_str() );
				}

				// TODO: Delete folders
				if( ImGui::MenuItem( "Force Delete Folder" ) )
				{
					for( auto& rItem : m_SelectedItems )
					{
						rItem->Delete();
					}
				}
			}
			else // File actions
			{
				if( ImGui::MenuItem( "Delete" ) )
				{
					for( auto& rItem : m_SelectedItems )
					{
						if( AssetManager::Get()->DoesAssetHaveDependencies( rItem->GetAsset() ) )
						{
							m_ItemsToDelete.insert_range( m_ItemsToDelete.end(), m_SelectedItems );
						}
						else
						{
							// TODO: We may want to use an "Are you sure you want to delete this Asset?" popup, but maybe not
							//       could be controlled from Engine Settings.
							rItem->Delete();
						}
					}

					m_SelectedItems.clear();
				}

				if( ImGui::MenuItem( "Copy Asset ID" ) )
				{
					std::string text;
					for( auto& rItem : m_SelectedItems )
					{
						text += std::format( "{0} ", ( uint64_t ) rItem->GetAssetID() );
					}

					/*
					* Await MSVC
					text = std::views::transform( m_SelectedItems, []( const auto& rItem )
					{
						return std::format( "{0}", rItem->GetAssetID() );
					} ) | std::ranges::join_with( "," );
					*/

					ImGui::SetClipboardText( text.c_str() );
				}

				if( ImGui::MenuItem( "Duplicate Asset" ) )
				{
					DuplicateAsset( m_SelectedItems[ 0 ]->GetAsset() );
				}

				if( ImGui::MenuItem( "Regenerate Thumbnail" ) )
				{
					for( auto& rItem : m_SelectedItems )
					{
						ContentBrowserThumbnailCache::Get().Invalidate( rItem->GetAsset() );
					}
				}

				if( ImGui::MenuItem( "Show In Explorer" ) )
				{
					for( auto& rItem : m_SelectedItems )
					{
						Application::Get()->OpenNativeFileExplorer( rItem->Path(), true );
					}
				}

				// TODO: Allow for more than one
				if( m_SelectedItems.size() == 1 )
				{
					for( auto& rItem : m_SelectedItems )
					{
						const auto type = rItem->GetAsset()->Type;
						if( AssetManager::Get()->IsAssetTypeReimportable( type ) )
						{
							if( ImGui::MenuItem( "Reimport" ) )
							{
								m_CurrentImportPopup = AssetImportPopupAuxiliary::CreatePopupFromAssetTypeReimport( rItem->GetAsset(), m_CurrentPath );
								m_CurrentImportPopup->SetIsReimport( true, rItem->GetAssetID() );
								m_CurrentImportPopup->Initialise();
							}
						}

						if( type == AssetType::Texture )
						{
							if( ImGui::MenuItem( "Create Material from texture" ) )
							{
								auto newPath = std::filesystem::path( m_CurrentPath / rItem->Filename() );
								newPath += std::filesystem::path( ".smaterial" );
								
								const uint32_t count = GetFilenameCount( std::format( "{0}.smaterial", rItem->Filename().string() ) );
								if( count >= 1 )
								{
									newPath.replace_filename( std::format( "{0} ({1}).smaterial", rItem->Filename().string(), count ) );
								}

								m_CurrentCreationPopup = std::make_shared<MaterialAssetCreationPopup>( newPath );
								m_CurrentCreationPopup->Initialise();
								m_CurrentCreationPopup->SetOnActionFunction( SAT_BIND_EVENT_FN( OnAssetCreated_OnStateChange ) );
								
								PendingMaterialCreationData newData{};
								newData.AlbedoTextureID = rItem->GetAssetID();
								m_PendingMaterialCreationData = newData;
							}
						}
					}
				}

				if( m_Searching )
				{
					if( ImGui::MenuItem( "Open item location" ) )
					{
						// Use the most recently selected item.
						// because the idea is that if the user has multiple selected items then the one that is
						// currently selected will be the most recent one at the back of the vector.
						const auto item = m_SelectedItems.back();
						const auto pathToDir = item->Path().parent_path();

						// TODO: Make the following functions a single function.
						m_CurrentPath = pathToDir;

						ClearSelection();
						ClearSearchQuery();
						m_Searching = false;

						UpdateFiles( true );
					}
				}
			}
		}
		else
			AssetsPopupContextMenu();
	}

	void ContentBrowserPanel::AssetsPopupContextMenu()
	{
		// NON-SELECTED ITEMS ACTIONS (WHEN RIGHT CLICKING ON PANEL, ONLY WHEN VIEWING ASSETS)
		if( ImGui::BeginMenu( "Import" ) )
		{
			// Import externally.
			if( ImGui::MenuItem( "Browse" ) )
			{
				const std::filesystem::path path = Application::Get()->OpenFile( "Supported asset types (*.fbx *.gltf *.glb *.png *.tga *.jpeg *.jpg *wav *.ogg *.mp3 *.ttf)|fbx,gltf,glb,png,tga,jpeg,jpg,wav,ogg,mp3,ttf" );

				if( !path.empty() )
				{
					m_PendingAssetPathsToImport.push_back( path );
				}
			}

			if( ImGui::MenuItem( "Bulk Import" ) )
			{
				const auto paths = Application::Get()->OpenMultipleFiles( "Supported asset types (*.fbx *.gltf *.glb *.png *.tga *.jpeg *.jpg *wav *.ogg *.mp3 *.ttf)|fbx,gltf,glb,png,tga,jpeg,jpg,wav,ogg,mp3,ttf" );

				m_PendingAssetPathsToImport.reserve( paths.size() );

				for( const auto& rPath : paths )
				{
					m_PendingAssetPathsToImport.push_back( rPath );
				}
			}

			ImGui::EndMenu();
		}

		if( ImGui::BeginMenu( "Create" ) )
		{
			if( ImGui::MenuItem( "New Folder" ) )
			{
				auto newPath = m_CurrentPath / "New Folder";
				uint32_t count = GetFilenameCount( "New Folder", true );

				if( count >= 1 )
				{
					newPath.replace_filename( std::format( "{0} ({1})", "New Folder", count ) );
				}

				std::filesystem::create_directories( newPath );

				UpdateFiles( true );
				FindAndRenameItem( newPath.stem() );
			}

			if( ImGui::MenuItem( "New Material" ) )
			{
				auto newPath = m_CurrentPath / "Untitled Material.smaterial";
				
				const uint32_t count = GetFilenameCount( "Untitled Material.smaterial" );
				if( count >= 1 )
				{
					newPath.replace_filename( std::format( "{0} ({1}).smaterial", "Untitled Material", count ) );
				}

				m_CurrentCreationPopup = std::make_shared<MaterialAssetCreationPopup>( newPath );
				m_CurrentCreationPopup->Initialise();
				m_CurrentCreationPopup->SetOnActionFunction( SAT_BIND_EVENT_FN( OnAssetCreated_OnStateChange ) );
			}

			if( ImGui::MenuItem( "New Shader" ) )
			{
				auto id = AssetManager::Get()->CreateAsset( AssetType::ShaderPrototype );
				auto asset = AssetManager::Get()->FindAsset( id );
				auto newPath = m_CurrentPath / "Untitled Shader.sgsl";
				uint32_t count = GetFilenameCount( "Untitled Shader.sgsl" );

				if( count >= 1 )
				{
					newPath.replace_filename( std::format( "{0} ({1}).sgsl", "Untitled Shader", count ) );
				}

				asset->SetAbsolutePath( newPath );
				Ref<ShaderAsset> shaderAsset = Ref<ShaderAsset>::Create( asset );
				
#if !defined(SAT_DIST)
				shaderAsset->CopyTemplateFile();
#endif
				AssetManager::Get()->Save();

				UpdateFiles( true );
				FindAndRenameItem( asset->Name );
			}
			
			if( ImGui::MenuItem( "New Physics Material" ) )
			{
				auto id = AssetManager::Get()->CreateAsset( AssetType::PhysicsMaterial );
				auto asset = AssetManager::Get()->FindAsset( id );
				auto newPath = m_CurrentPath / "Untitled Physics Material.sphymaterial";

				uint32_t count = GetFilenameCount( "Untitled Physics Material.sphymaterial" );

				if( count >= 1 )
				{
					newPath.replace_filename( std::format( "{0} ({1}).sphymaterial", "Untitled Physics Material", count ) );
				}

				asset->SetAbsolutePath( newPath );
				auto materialAsset = Ref<PhysicsMaterialAsset>::Create( asset, 1.0f, 0.5f );

				PhysicsMaterialAssetSerialiser mas;
				mas.Serialise( materialAsset );

				AssetManager::Get()->Save();

				UpdateFiles( true );
				FindAndRenameItem( asset->Name );
			}

			if( ImGui::MenuItem( "New Scene" ) )
			{
				auto id = AssetManager::Get()->CreateAsset( AssetType::Scene );
				auto asset = AssetManager::Get()->FindAsset( id );
				auto newPath = m_CurrentPath / "Empty Scene.scene";
				uint32_t count = GetFilenameCount( "Empty Scene.scene" );

				if( count >= 1 )
				{
					newPath.replace_filename( std::format( "{0} ({1}).scene", "Empty Scene", count ) );
				}

				asset->SetAbsolutePath( newPath );

				// Only set id and path, temporary asset
				Ref<Scene> newScene = Ref<Scene>::Create();
				newScene->SetAbsolutePath( newPath );
				newScene->ID = id;

				Scene* CurrentScene = g_ActiveScene;
				Scene::SetActiveScene( newScene.Get() );

				SceneSerialiser ss( newScene );
				ss.Serialise();

				Scene::SetActiveScene( CurrentScene );

				AssetManager::Get()->Save();

				UpdateFiles( true );
				FindAndRenameItem( newScene->Name );
			}

			if( ImGui::MenuItem( "New Graph Sound" ) )
			{
				auto id = AssetManager::Get()->CreateAsset( AssetType::GraphSound );
				auto asset = AssetManager::Get()->FindAsset( id );
				auto newPath = m_CurrentPath / "New Sound Editor.gsnd";
				uint32_t count = GetFilenameCount( "New Sound Editor.gsnd" );

				if( count >= 1 )
					newPath.replace_filename( std::format( "{0} ({1}).gsnd", "Empty Sound Editor", count ) );

				asset->SetAbsolutePath( newPath );

				SharedPtr<SoundGraph> soundGraph = SharedPtr<SoundGraph>::Create( id );
				soundGraph->SetupNewNodeEditor();
				soundGraph->NcSetCustomName( newPath.filename().string() );
				soundGraph->SaveAndMarkClean();

				UpdateFiles( true );
				FindAndRenameItem( asset->Name );
			}

			if( ImGui::MenuItem( "New Behaviour Tree" ) )
			{
				auto id = AssetManager::Get()->CreateAsset( AssetType::BehaviourTree );
				auto asset = AssetManager::Get()->FindAsset( id );
				auto newPath = m_CurrentPath / "New Behaviour Tree.sbt";
				uint32_t count = GetFilenameCount( "New Behaviour Tree.sbt" );

				if( count >= 1 )
					newPath.replace_filename( std::format( "{0} ({1}).sbt", "New Behaviour Tree", count ) );

				asset->SetAbsolutePath( newPath );

				SharedPtr<BehaviourTreeNodeEditor> behaviourTree = SharedPtr<BehaviourTreeNodeEditor>::Create( id );
				behaviourTree->SetupNewNodeEditor();
				behaviourTree->NcSetCustomName( newPath.filename().string() );
				behaviourTree->SaveAndMarkClean();

				UpdateFiles( true );
				FindAndRenameItem( asset->Name );
			}

			if( ImGui::MenuItem( "New Blackboard" ) )
			{
				auto id = AssetManager::Get()->CreateAsset( AssetType::BehaviourTreeMemory );
				auto asset = AssetManager::Get()->FindAsset( id );
				auto newPath = m_CurrentPath / "New Blackboard.sbtm";
				uint32_t count = GetFilenameCount( "New Blackboard.sbtm" );

				if( count >= 1 )
					newPath.replace_filename( std::format( "{0} ({1}).sbtm", "New Blackboard", count ) );

				asset->SetAbsolutePath( newPath );
				Ref<BlackboardSpecificationAsset> spec = Ref<BlackboardSpecificationAsset>::Create( asset );

				BlackboardAssetSerialiser btms;
				btms.Serialise( spec );

				AssetManager::Get()->Save();

				UpdateFiles( true );
				FindAndRenameItem( asset->Name );
			}

			if( ImGui::MenuItem( "New Animation Controller" ) )
			{
				const auto id = AssetManager::Get()->CreateAsset( AssetType::AnimationController );
				auto asset = AssetManager::Get()->FindAsset( id );
				auto newPath = m_CurrentPath / "New Animation Controller.sac";
				const uint32_t count = GetFilenameCount( "New Animation Controller.sac" );

				if( count >= 1 )
					newPath.replace_filename( std::format( "{0} ({1}).sac", "New Animation Controller", count ) );

				asset->SetAbsolutePath( newPath );

				SharedPtr<AnimGraph> animGraph = SharedPtr<AnimGraph>::Create( id );
				animGraph->SetupNewNodeEditor();
				animGraph->NcSetCustomName( newPath.filename().string() );
				animGraph->SaveAndMarkClean();

				AssetManager::Get()->Save();

				UpdateFiles( true );
				FindAndRenameItem( asset->Name );
			}

			if( ImGui::MenuItem( "New Styling Profile" ) )
			{
				const auto id = AssetManager::Get()->CreateAsset( AssetType::StyleProfile );
				auto asset = AssetManager::Get()->FindAsset( id );
				auto newPath = m_CurrentPath / "New Style Profile.ssp";
				uint32_t count = GetFilenameCount( "New Style Profile.ssp" );

				if( count >= 1 )
					newPath.replace_filename( std::format( "{0} ({1}).ssp", "New Style Profile", count ) );

				asset->SetAbsolutePath( newPath );
				Ref<AluraStylingProfile> styleProf = Ref<AluraStylingProfile>::Create( asset );

				AluraStylingProfileAssetSerialiser ssp;
				ssp.Serialise( styleProf );

				AssetManager::Get()->Save();

				UpdateFiles( true );
				FindAndRenameItem( asset->Name );
			}

			if( ImGui::MenuItem( "New Physics Surface Registry" ) )
			{
				const auto id = AssetManager::Get()->CreateAsset( AssetType::PhysSurfaceRegistry );
				auto asset = AssetManager::Get()->FindAsset( id );
				auto newPath = m_CurrentPath / "New Surface Registry.spsr";
				uint32_t count = GetFilenameCount( "New Surface Registry.spsr" );

				if( count >= 1 )
					newPath.replace_filename( std::format( "{0} ({1}).spsr", "New Surface Registry", count ) );

				asset->SetAbsolutePath( newPath );

				Ref<PhysicsSurfaceRegistryAsset> registry = Ref<PhysicsSurfaceRegistryAsset>::Create( asset );

				PhysicsSurfaceRegistryAssetSerialiser psras;
				psras.Serialise( registry );

				AssetManager::Get()->Save();

				UpdateFiles( true );
				FindAndRenameItem( asset->Name );
			}

			if( ImGui::MenuItem( "New Localisation Table" ) )
			{
				const auto id = AssetManager::Get()->CreateAsset( AssetType::LocalisationTable );
				auto asset = AssetManager::Get()->FindAsset( id );
				auto newPath = m_CurrentPath / "New Loc Table.slt";
				uint32_t count = GetFilenameCount( "New Loc Table.slt" );

				if( count >= 1 )
					newPath.replace_filename( std::format( "{0} ({1}).slt", "New Loc Table", count ) );

				asset->SetAbsolutePath( newPath );

				Ref<LocalisationTableAsset> locTable = Ref<LocalisationTableAsset>::Create( asset );

				LocalisationTableAssetSerialiser ltas;
				ltas.Serialise( locTable );

				AssetManager::Get()->Save();

				UpdateFiles( true );
				FindAndRenameItem( asset->Name );
			}

			if( ImGui::MenuItem( "New Camera Shake" ) )
			{
				const auto id = AssetManager::Get()->CreateAsset( AssetType::CameraShakeDescriptor );
				auto asset = AssetManager::Get()->FindAsset( id );
				auto newPath = m_CurrentPath / "New Camera Shake.scs";
				uint32_t count = GetFilenameCount( "New Camera Shake.scs" );

				if( count >= 1 )
					newPath.replace_filename( std::format( "{0} ({1}).scs", "New Camera Shake", count ) );

				asset->SetAbsolutePath( newPath );

				Ref<CameraShakeDescriptorAsset> camShakeAsset = Ref<CameraShakeDescriptorAsset>::Create( asset );

				CameraShakeDescriptorAssetSerialiser csdas;
				csdas.Serialise( camShakeAsset );

				AssetManager::Get()->Save();

				UpdateFiles( true );
				FindAndRenameItem( asset->Name );
			}

			if( ImGui::MenuItem( "New Class Instance" ) )
			{
				m_OpenClassInstancePopup = true;
			}

			ImGui::EndMenu();
		}

		if( ImGui::MenuItem( "Show folder in explorer" ) )
		{
			Application::Get()->OpenNativeFileExplorer( m_CurrentPath );
		}
	}

	void ContentBrowserPanel::ScriptsPopupContextMenu()
	{
		if( ImGui::BeginMenu( "Create" ) )
		{
			if( ImGui::MenuItem( "New Class" ) )
			{
				m_OpenScriptsPopup = true;
			}

			ImGui::EndMenu();
		}
	}

	void ContentBrowserPanel::OnFilewatchEvent( const std::wstring& rPath, const filewatch::Event Event )
	{
		switch( Event )
		{
			case filewatch::Event::added:
			case filewatch::Event::removed:
			{
				ClearSearchQuery();
				UpdateFiles( true );
			} break;

			case filewatch::Event::modified:
			{

			} break;

			case filewatch::Event::renamed_new:
			case filewatch::Event::renamed_old:
			{
				//				ClearSearchQuery();
				//				UpdateFiles( true );
			} break;

			default:
				break;
		}
	}

	Ref<ContentBrowserItem> ContentBrowserPanel::GetActiveHoveredItem()
	{
		const auto Itr = std::find_if( m_Files.begin(), m_Files.end(), []( auto& rItem ) { return rItem->IsHovered(); } );

		if( Itr != m_Files.end() )
			return *Itr;

		return nullptr;
	}

	void ContentBrowserPanel::BuildSearchList()
	{
		if( m_ValidSearchFiles.size() )
			m_ValidSearchFiles.clear();

		for( const auto& rEntry : std::filesystem::recursive_directory_iterator( m_CurrentViewModeDirectory ) )
		{
			const std::filesystem::path& rPath = rEntry.path();

			if( m_TextFilter.PassFilter( rPath.filename().string().c_str() ) )
			{
				Ref<ContentBrowserItem> item = Ref<ContentBrowserItem>::Create( rEntry, ContentBrowserItemType::Asset );
				item->SetSelectedFn( SAT_BIND_EVENT_FN( ContentBrowserPanel::OnItemSelected ) );

				if( const auto Itr = std::find( m_ValidSearchFiles.begin(), m_ValidSearchFiles.end(), item ); Itr != m_ValidSearchFiles.end() )
				{
					if( !std::filesystem::exists( rEntry ) )
						m_ValidSearchFiles.erase( Itr, m_ValidSearchFiles.end() );

					continue;
				}

				if( !rEntry.is_directory() )
				{
					if( ExtensionToAssetType( rPath.extension().string() ) == AssetType::Unknown )
						continue;
				}

				m_ValidSearchFiles.push_back( item );
			}
		}
	}

	void ContentBrowserPanel::OnImGuiRender()
	{
		if( ImGui::Begin( "Content Browser", &m_Open ) )
		{
			if( m_ChangeDirectory )
			{
				ClearSearchQuery();
				UpdateFiles( true );

				m_ChangeDirectory = false;
			}

			ImGui::PushStyleColor( ImGuiCol_ChildBg, ImVec4( 0.0f, 0.0f, 0.0f, 0.0f ) );

			ImGui::BeginChild( "Top Bar", ImVec2( 0, 30 ), false, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse );

			DrawTopBar();

			ImGui::EndChild();

			ImGui::BeginChild( "Folder Tree", ImVec2( 200, 0 ), false );

			if( Auxiliary::TreeNode( Project::GetActiveProject()->GetConfig().Name.c_str() ) )
			{
				DrawRootFolder( CBViewMode::Assets );
				DrawRootFolder( CBViewMode::Scripts );

				Auxiliary::EndTreeNode();
			}

			ImGui::EndChild();

			ImGui::SameLine();

			ImGui::BeginChild( "Folder Contents", ImVec2( 0, 0 ), false );

			// Search
			ImGui::BeginHorizontal( "##cbfinder" );

			if( m_TextFilter.DrawWithHint( "##contentfinder", "Search for content", 436.0f ) )
			{
				m_Searching = m_TextFilter.IsActive();
				BuildSearchList();
			}

			ImGui::EndHorizontal();

			// Content begin...
			ContentBrowserThumbnailCache::Get().UpdateCache();

			ImGui::PushStyleColor( ImGuiCol_Button, ImVec4( 0.0f, 0.0f, 0.0f, 0.0f ) );
			ImGui::PushStyleColor( ImGuiCol_ButtonHovered, ImVec4( 0.3f, 0.3f, 0.3f, 0.35f ) );

			auto drawTextCentredForNoAssets = []( const char* pText )
			{
				Auxiliary::ScopedStyleColor col( ImGuiCol_Text, ImGui::GetColorU32( ImGuiCol_TextDisabled ) );
				const ImVec2 textSize = ImGui::CalcTextSize( pText );
				ImGui::SetCursorPos( ImVec2( ( ImGui::GetWindowSize() - textSize ) * 0.5f ) );
				ImGui::Text( "%s", pText );
			};

			if( !m_Searching && m_Files.empty() )
			{
				switch( m_ViewMode )
				{
					case Saturn::CBViewMode::Scripts:
						drawTextCentredForNoAssets( "You may need to compile the game in order for classes to show up in the Content Browser Panel." );
						break;

					case CBViewMode::Assets:
						drawTextCentredForNoAssets( "Right click to create/import assets." );
						break;

					default:
						break;
				}
			}
			else if( m_Searching && m_ValidSearchFiles.empty() )
			{
				drawTextCentredForNoAssets( "No assets could be found matching that search criteria." );
			}

			// Process pending deletions
			if( m_ItemsToDelete.size() )
			{
				auto& rCurrentItemInQueue = m_ItemsToDelete.front();

				// We need to check again, because the assets that were previously
				// needed could of just been deleted.
				if( AssetManager::Get()->DoesAssetHaveDependencies( rCurrentItemInQueue->GetAsset() ) )
				{
					m_ShowDeleteAssetPopup = true;
				}
				else
				{
					rCurrentItemInQueue->Delete();

					m_ItemsToDelete.erase( std::remove( m_ItemsToDelete.begin(), m_ItemsToDelete.end(), rCurrentItemInQueue ) );
				}
			}

			constexpr float kPadding = 16.0f;
			constexpr int kThumbnailSizeX = 180;
			constexpr int kThumbnailSizeY = 180;
			constexpr int kCellSize = kThumbnailSizeX + static_cast< int >( kPadding );
			const float panelWidth = ImGui::GetContentRegionAvail().x - 20.0f + ImGui::GetStyle().ScrollbarSize;

			int columnCount = ( int ) ( panelWidth / kCellSize );
			if( columnCount < 1 ) columnCount = 1;

			ImGui::Columns( columnCount, 0, false );

			if( m_Searching )
			{
				DrawItemsClipped( m_ValidSearchFiles, { kThumbnailSizeX, kThumbnailSizeY }, kPadding, columnCount );

				// No longer searching, means that user has clicked on a file/folder.
				if( !m_Searching )
					ClearSearchQuery();
			}
			else
			{
				if( m_RenderUnclipped )
				{
					DrawItemsUnclipped( m_Files, { kThumbnailSizeX, kThumbnailSizeY }, kPadding );
				}
				else
				{
					DrawItemsClipped( m_Files, { kThumbnailSizeX, kThumbnailSizeY }, kPadding, columnCount );
				}
			}

			if( !m_Searching && m_ValidSearchFiles.size() )
				m_ValidSearchFiles.clear();

			if( ImGui::IsMouseDown( 0 ) && ImGui::IsWindowHovered() )
			{
				const auto& map = m_Searching ? m_ValidSearchFiles : m_Files;
				const auto hoveredItems = std::count_if( map.begin(), map.end(),
					[]( const auto& rItem )
				{
					return rItem->IsHovered();
				} );

				if( m_SelectedItems.size() && hoveredItems == 0 )
				{
					ClearSelection();
				}
			}

			ImGui::Columns( 1 );

			ImGui::PopStyleColor( 2 );

			// CONTEXT MENU (RIGHT CLICK MENU)
			if( ImGui::BeginPopupContextWindow( "CB_ItemAction", ImGuiPopupFlags_MouseButtonRight ) )
			{
				Auxiliary::DisabledFlag disabledIfReadOnly( m_IsReadOnly );

				switch( m_ViewMode )
				{
					case CBViewMode::Assets:
						DrawBaseContextMenu();
						break;

					case CBViewMode::Scripts:
						ScriptsPopupContextMenu();
						break;
				}

				disabledIfReadOnly.Pop();
				ImGui::EndPopup();
			}

			HandleCreationPopup();
			HandleImportPopups();

			DrawDeleteAssetPopup();

			if( m_OpenScriptsPopup ) DrawCreateNewClassPopupModal();

			if( m_OpenClassInstancePopup )
				ImGui::OpenPopup( "Create New Class Instance (Prefab)##Create_ClassIns" );

			ImGui::SetNextWindowSize( { 350.0F, 0.0F } );
			if( ImGui::BeginPopupModal( "Create New Class Instance (Prefab)##Create_ClassIns", &m_OpenClassInstancePopup, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings ) )
			{
				bool PopupModified = false;

				ImGui::BeginHorizontal( "##inputH" );

				ImGui::Text( "Name:" );
				Auxiliary::InputText( "##instanceName", &m_ClassInstanceName );

				ImGui::EndHorizontal();

				ImGui::Text( "Choose Parent class" );

				if( ImGui::BeginListBox( "##CLASSES_INST", ImVec2( -FLT_MIN, 0.0f ) ) )
				{
					// Root Tree
					DrawClassHierarchy( "SObject", SObject::StaticClass() );

					ImGui::EndListBox();
				}

				Auxiliary::DisabledFlag disabled( m_ClassInstanceName.empty() );

				if( ImGui::Button( "Create" ) )
				{
					// First, create the asset.
					Ref<Asset> prefabAsset = AssetManager::Get()->FindAsset( AssetManager::Get()->CreateAsset( AssetType::Prefab ) );
					Ref<Prefab> prefab = prefabAsset.As<Prefab>();
					prefab = Ref<Prefab>::Create();

					// Setup the asset
					std::filesystem::path path = m_CurrentPath / m_ClassInstanceName;
					path.replace_extension( ".prefab" );

					prefab->SetAbsolutePath( path );
					prefab->Name = m_ClassInstanceName;
					prefab->ID = prefabAsset->ID;
					prefab->Type = prefabAsset->Type;

					// Create the source entity.
					SharedPtr<Entity> sourceEntity = nullptr;

					sourceEntity = g_ActiveScene->CreateEntityWithIDScript( UUID(), m_ClassInstanceName, m_pSelectedMetadata->GetName(), false );

					prefab->InitPrefab( sourceEntity );

					// Delete the temporary source entity from the current scene.
					g_ActiveScene->DeleteEntity( sourceEntity, true, 0 );

					// Save the prefab.
					PrefabSerialiser ps;
					ps.Serialise( prefab );

					prefabAsset->SetAbsolutePath( path );
					AssetManager::Get()->Save();

					PopupModified = true;
				}

				disabled.Pop();

				if( PopupModified )
				{
					m_OpenClassInstancePopup = false;
					m_ClassInstanceName.clear();

					ImGui::CloseCurrentPopup();
				}

				ImGui::EndPopup();
			}

			ImGui::EndChild();

			ImGui::PopStyleColor();

			m_WindowFocused = ImGui::IsWindowFocused( ImGuiFocusedFlags_ChildWindows );
		}

		ImGui::End();
	}

	void ContentBrowserPanel::OnEvent( Event& rEvent )
	{
		switch( rEvent.Type )
		{
			case EventType::KeyPressed:
			{
				if( m_WindowFocused )
				{
					OnKeyPressed( ( RubyKeyEvent& ) rEvent );
				}
			} break;

			case EventType::MousePressed:
			{
				if( m_WindowFocused )
				{
					RubyMouseEvent& mouseEvent = ( RubyMouseEvent& ) rEvent;

					if( mouseEvent.GetButton() == RubyMouseButton_Extra1 )
					{
						UndoQuickAction();
					}
					else if( mouseEvent.GetButton() == RubyMouseButton_Extra2 )
					{
						RedoQuickAction();
					}
				}
			} break;

			case EventType::CBMoveItem:
			{
				if( m_WindowFocused )
				{
					// TOOD: Suspend filewatcher.
					CBMoveItemEvent& rMoveEvent = ( CBMoveItemEvent& ) rEvent;

					if( rMoveEvent.GetSourceItem() && rMoveEvent.GetDestinationItem() )
					{
						// Perform move action
						MoveItemToItem( rMoveEvent.GetSourceItem(), rMoveEvent.GetDestinationItem() );
					}
				}
			} break;

			case EventType::CBBrowseToItem:
			{
				CBBrowseToItemEvent& rBrowseEvent = ( CBBrowseToItemEvent& ) rEvent;
				BrowseToItem( rBrowseEvent.GetPath(), rBrowseEvent.GetAssetID() );
			} break;

			default:
				break;
		}
	}

	void ContentBrowserPanel::DrawClassHierarchy( const std::string& rKeyName, const SClass* pClass )
	{
		ImGuiTreeNodeFlags Flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick | ImGuiTreeNodeFlags_SpanAvailWidth;

		if( m_pSelectedMetadata )
			m_pSelectedMetadata->GetName() == rKeyName ? Flags |= ImGuiTreeNodeFlags_Selected : 0;

		const bool opened = ImGui::TreeNodeEx( rKeyName.c_str(), Flags );

		if( ImGui::IsItemClicked() )
		{
			m_pSelectedMetadata = pClass;
		}

		if( opened )
		{
			ClassMetadataHandler::Get().EachClassNode2( pClass,
				[ & ]( const auto pNextClassNode )
			{
				const SClass* pClass = pNextClassNode.pClassPtr;

				const auto& rParentClassName = pClass->GetParentClass() != nullptr ? pClass->GetParentClass()->GetName() : "";

				// Draw next set of classes if name machetes.
				if( rParentClassName == rKeyName )
				{
					DrawClassHierarchy( pClass->GetName(), pClass );
				}
			} );

			Auxiliary::EndTreeNode();
		}
	}

	//////////////////////////////////////////////////////////////////////////
	// POPUPS

	void ContentBrowserPanel::DrawNotReadyImportPopup()
	{
		ImGui::OpenPopup( "Please wait##ASSETINIT" );

		ImGui::SetNextWindowPos( ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2( 0.5f, 0.5f ) );
		if( ImGui::BeginPopupModal( "Please wait##ASSETINIT", nullptr, ImGuiWindowFlags_NoSavedSettings ) )
		{
			ImGui::Text( "Initialising..." );

			ImGui::EndPopup();
		}
	}

	void ContentBrowserPanel::DrawErrorImportPopup()
	{
		ImGui::OpenPopup( "Error when importing##ASSERROR" );

		ImGui::SetNextWindowPos( ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2( 0.5f, 0.5f ) );
		if( ImGui::BeginPopupModal( "Error when importing##ASSERROR", nullptr, ImGuiWindowFlags_NoSavedSettings ) )
		{
			if( m_CurrentImportPopup == nullptr )
			{
				ImGui::Text( "Error while displaying the error!" );
				ImGui::EndPopup();

				return;
			}

			m_CurrentImportPopup->DrawErrorTextAndDescription();

			ImGui::Separator();

			if( ImGui::Button( "Okay" ) )
			{
				m_CurrentImportPopup.reset();
				ImGui::CloseCurrentPopup();
			}

			ImGui::EndPopup();
		}
	}

	void ContentBrowserPanel::DrawDeleteAssetPopup()
	{
#if !defined(SAT_DIST)
		if( m_ShowDeleteAssetPopup )
			ImGui::OpenPopup( "Delete Asset##DELETEASSET" );

		ImGui::SetNextWindowPos( ImGui::GetMainViewport()->GetCenter(), ImGuiCond_FirstUseEver, ImVec2( 0.5f, 0.5f ) );
		if( ImGui::BeginPopupModal( "Delete Asset##DELETEASSET", nullptr, ImGuiWindowFlags_NoSavedSettings ) )
		{
			auto& rItemToDelete = m_ItemsToDelete.front();

			Ref<Asset> assetToDelete = rItemToDelete->GetAsset();
			auto& rMemoryDependencies = AssetManager::Get()->GetAssetDependenciesForAsset( assetToDelete );
			auto& rPureDependencies = AssetManager::Get()->GetPureAssetDependenciesForAsset( assetToDelete );

			ImGui::Text( "Are you sure you want to delete this asset?" );

			const auto boldFont = ImGui::GetIO().Fonts->Fonts[ 1 ];
			ImGui::PushFont( boldFont );
			ImGui::Text( "This action can not be undone." );
			ImGui::PopFont();

			ImGui::Text( "%s has %i Asset Dependencies and %i memory dependencies.", assetToDelete->Name.c_str(), rPureDependencies.size(), rMemoryDependencies.size() );

			ImGui::Text( "Deleting the asset cause everything that depends on \"%s\" to be invalid unless a replacement is given.", assetToDelete->Name.c_str() );

			ImGui::Text( "Because this Asset may have memory dependencies the Undo/Redo history will be cleared." );

			ImGui::Spacing();

			ImGui::Text( "Asset Dependencies:" );
			if( ImGui::BeginListBox( "##listpuredeps" ) )
			{
				for( AssetID id : rPureDependencies )
				{
					Ref<Asset> dependent = AssetManager::Get()->FindAsset( id );
					if( !dependent )
						ImGui::Selectable( "<NULL DEPENDENT>" );
					else
						ImGui::Selectable( dependent->Name.c_str() );
				}

				ImGui::EndListBox();
			}

			ImGui::Text( "Plus %i memory dependencies (entities, components other places in memory)", rMemoryDependencies.size() );

			ImGui::Separator();

			constexpr int OPTIONS_COUNT = 3;

			bool open = false;
			static AssetID s_ID = 0;

			if( ImGui::BeginTable( "OptionsTable", OPTIONS_COUNT, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoSavedSettings ) )
			{
				ImGui::TableSetupColumn( "Replace", ImGuiTableColumnFlags_WidthStretch );
				ImGui::TableSetupColumn( "Force Delete", ImGuiTableColumnFlags_WidthStretch );
				ImGui::TableSetupColumn( "Cancel", ImGuiTableColumnFlags_WidthStretch );

				ImGui::TableNextRow();

				// First column
				ImGui::TableSetColumnIndex( 0 );
				ImGui::Text( "Delete the asset and replace with a pre-existing asset." );

				if( Auxiliary::ImageButton( EditorIcons::GetIcon( "Inspect" ), ImVec2( 24.0f, 24.0f ) ) )
				{
					open ^= 1;
				}

				Auxiliary::DrawAssetFinder( assetToDelete->Type, &open, s_ID, assetToDelete->ID );

				std::string name = s_ID == 0 ? "No replacement" : std::to_string( s_ID );

				ImGui::SameLine();
				ImGui::InputText( "##replacementAsset", ( char* ) name.c_str(), name.size(), ImGuiInputTextFlags_ReadOnly );

				// Second column
				ImGui::TableSetColumnIndex( 1 );
				ImGui::Text( "Force delete the asset." );
				ImGui::Text( "This will cause issues when loading assets. Only use this as a last resort!" );

				// Third column
				ImGui::TableSetColumnIndex( 2 );
				ImGui::Text( "Cancel the operation." );

				ImGui::EndTable();
			}

			if( ImGui::BeginTable( "ButtonTable", OPTIONS_COUNT, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoSavedSettings ) )
			{
				ImGui::TableNextRow();

				ImGui::PushStyleColor( ImGuiCol_Button, ImColor( 196, 18, 18, 255 ).Value );
				ImGui::PushStyleColor( ImGuiCol_ButtonHovered, ImVec4( 0.8f, 0.0f, 0.0f, 1.0f ) );
				ImGui::PushStyleColor( ImGuiCol_ButtonActive, ImVec4( 0.6f, 0.0f, 0.0f, 1.0f ) );

				ImGui::TableSetColumnIndex( 0 );
				Auxiliary::DisabledFlag flag( s_ID == 0 );

				if( ImGui::Button( "Replace & Delete" ) )
				{
					for( MemoryAssetDependencyBase* pDependent : rMemoryDependencies )
					{
						pDependent->OnUpdate( s_ID );
					}

					for( AssetID assetID : rPureDependencies )
					{
						AssetManager::Get()->UpdateAssetDependency( rItemToDelete->GetAssetID(), assetID, s_ID );
					}

					s_ID = 0;

					GlobalUndoRedoGroup::Get()->ClearAll();

					rItemToDelete->Delete();
					m_ItemsToDelete.erase( std::remove( m_ItemsToDelete.begin(), m_ItemsToDelete.end(), rItemToDelete ) );

					m_ShowDeleteAssetPopup = false;
					ImGui::CloseCurrentPopup();
				}

				flag.Pop();

				ImGui::PopStyleColor( 3 );

				// Force delete button
				ImGui::TableSetColumnIndex( 1 );
				ImGui::PushStyleColor( ImGuiCol_Button, ImColor( 196, 18, 18, 255 ).Value );
				ImGui::PushStyleColor( ImGuiCol_ButtonHovered, ImVec4( 0.8f, 0.0f, 0.0f, 1.0f ) );
				ImGui::PushStyleColor( ImGuiCol_ButtonActive, ImVec4( 0.6f, 0.0f, 0.0f, 1.0f ) );

				if( ImGui::Button( "Force Delete" ) )
				{
					for( MemoryAssetDependencyBase* pDependent : rMemoryDependencies )
					{
						pDependent->OnUpdate( 0 );
					}

					for( AssetID assetID : rPureDependencies )
					{
						AssetManager::Get()->UpdateAssetDependency( rItemToDelete->GetAssetID(), assetID, 0 );
					}

					AssetManager::Get()->UnregisterAllAssetDependencies( assetToDelete->ID );

					GlobalUndoRedoGroup::Get()->ClearAll();

					rItemToDelete->Delete();
					m_ItemsToDelete.erase( std::remove( m_ItemsToDelete.begin(), m_ItemsToDelete.end(), rItemToDelete ) );

					m_ShowDeleteAssetPopup = false;
					ImGui::CloseCurrentPopup();
				}

				ImGui::PopStyleColor( 3 );

				// Cancel button
				ImGui::TableSetColumnIndex( 2 );
				if( ImGui::Button( "Cancel" ) )
				{
					m_ItemsToDelete.erase( std::remove( m_ItemsToDelete.begin(), m_ItemsToDelete.end(), rItemToDelete ) );
					m_ShowDeleteAssetPopup = false;
					ImGui::CloseCurrentPopup();
				}

				ImGui::EndTable();
			}

			ImGui::EndPopup();
		}

		// We are just always going to assume that we are the last time to delete
		// even if we aren't.
		m_ShowDeleteAssetPopup = false;
#endif
	}

	//////////////////////////////////////////////////////////////////////////

	void ContentBrowserPanel::ClearSearchQuery()
	{
		m_TextFilter.Clear();
		m_ValidSearchFiles.clear();
	}

	void ContentBrowserPanel::ResetPath( const std::filesystem::path& rProjectRootPath )
	{
		ClearSearchQuery();
		// TEMP: We will soon have different quick actions that will allow us to undo/redo changing view modes.
		ClearQuickActions();

		m_ScriptPath = Project::GetActiveProject()->GetSourceDir();

		switch( m_ViewMode )
		{
			case Saturn::CBViewMode::Assets:
			{
				m_CurrentViewModeDirectory = rProjectRootPath / "Assets";
			} break;

			case Saturn::CBViewMode::Scripts:
			{
				m_CurrentViewModeDirectory = m_ScriptPath;
			} break;
		}

		// Only create a new watcher if the root path has changed e.g. going from assets to scripts.
		// Avoid destroying and creating new threads
		// Condition m_RootPath != m_CurrentViewModeDirectory is only true if the user wants to go to the root folder in the same view mode.
		if( m_RootPath != m_CurrentViewModeDirectory )
		{
			m_RootPath = m_CurrentViewModeDirectory;

			// TODO: Need to modify filewatch to fix some compile errors
			//		 but that can be done later.
#if defined(SAT_COMPILER_MSVC)
			m_Watcher = std::make_unique<filewatch::FileWatch<std::wstring>>( m_RootPath.wstring(),
				[this]( const auto& path, const filewatch::Event event )
				{
					OnFilewatchEvent( path, event );
				} );
#endif
		}
		else
			m_RootPath = m_CurrentViewModeDirectory;

		m_CurrentPath = m_CurrentViewModeDirectory;

		UpdateFiles( true );
	}

	void ContentBrowserPanel::BrowseToItem( const std::filesystem::path& rPath, AssetID id )
	{
		if( id == 0 || rPath.empty() )
			return;

		// First, browse to where the item is located as we may need to update the files
		// Then, find item and select it.
		const auto fullPath = Project::GetActiveProject()->FilepathAbs( rPath.parent_path() );

		// Force an update here don't wait until next frame
		if( m_CurrentPath != fullPath )
		{
			m_CurrentPath /= fullPath;

			ClearSelection();
			ClearSearchQuery();
			m_Searching = false;

			UpdateFiles( true );
		}

		for( auto& rItem : m_Files )
		{
			if( rItem->GetAssetID() == id )
			{
				ClearSelection();
				AddSelected( rItem );

				// We skip the clipper for one frame to allow the item to render and set it's scroll as then next time the will be visible.
				rItem->ScrollTo();

				m_RenderUnclipped = true;

				break;
			}
		}
	}

	void ContentBrowserPanel::GetContentFiles( bool clear )
	{
		for( auto& rEntry : std::filesystem::directory_iterator( m_CurrentPath ) )
		{
			Ref<ContentBrowserItem> item = Ref<ContentBrowserItem>::Create( rEntry, ContentBrowserItemType::Asset );
			item->SetSelectedFn( SAT_BIND_EVENT_FN( ContentBrowserPanel::OnItemSelected ) );

			// Item will never exist if we have cleared the list.
			if( !clear )
			{
				if( auto Itr = std::find( m_Files.begin(), m_Files.end(), item ); Itr != m_Files.end() )
				{
					if( !std::filesystem::exists( rEntry ) )
						m_Files.erase( Itr, m_Files.end() );

					continue;
				}
			}

			if( !rEntry.is_directory() )
			{
				if( ExtensionToAssetType( rEntry.path().extension().string() ) == AssetType::Unknown )
					continue;
			}

			m_Files.push_back( item );

			m_FilesNeedSorting = true;
		}
	}

	void ContentBrowserPanel::GetSourceFiles( bool clear )
	{
#if !defined(SAT_DIST)
		ClassMetadataHandler::Get().EveryClass(
			[ = ]( const auto* pClass )
		{
			if( ( pClass->GetFlags() & SC_NoExtendedMetadata ) == 0 )
			{
				Ref<ContentBrowserItem> item = Ref<ContentBrowserItem>::Create( std::filesystem::directory_entry( pClass->GetHeaderPath() ), ContentBrowserItemType::SourceItem );
				item->SetSelectedFn( SAT_BIND_EVENT_FN( ContentBrowserPanel::OnItemSelected ) );

				m_Files.push_back( item );
				m_FilesNeedSorting = true;
			}
		} );
#endif
	}

	void ContentBrowserPanel::UpdateFirstFolder()
	{
		m_FirstFolder = "";
		for( const auto& rEntry : std::filesystem::directory_iterator( m_CurrentPath ) )
		{
			if( rEntry.is_directory() )
			{
				m_FirstFolder = rEntry.path();
				break;
			}
		}
	}

	bool ContentBrowserPanel::ItemIsNotInSelectionList( const Ref<ContentBrowserItem>& rItem )
	{
		return std::find( m_SelectedItems.begin(), m_SelectedItems.end(), rItem ) == m_SelectedItems.end();
	}

	void ContentBrowserPanel::UndoQuickAction()
	{
		if( !m_QuickActionUndo.empty() )
		{
			auto& rAction = m_QuickActionUndo.back();

			m_CurrentPath = rAction.OldPath;
			m_ChangeDirectory = true;

			m_QuickActionRedo.push_back( rAction );
			m_QuickActionUndo.pop_back();
		}
	}

	void ContentBrowserPanel::RedoQuickAction()
	{
		if( !m_QuickActionRedo.empty() )
		{
			auto& rAction = m_QuickActionRedo.back();

			m_CurrentPath = rAction.NewPath;
			m_ChangeDirectory = true;

			m_QuickActionUndo.push_back( rAction );
			m_QuickActionRedo.pop_back();
		}
	}

	void ContentBrowserPanel::ClearQuickActions()
	{
		m_QuickActionRedo.clear();
		m_QuickActionUndo.clear();
	}

	void ContentBrowserPanel::AddQuickAction( const std::filesystem::path& rOldPath, const std::filesystem::path& rNewPath )
	{
		m_QuickActionUndo.push_back( { .OldPath = rOldPath, .NewPath = rNewPath } );
	}

	void ContentBrowserPanel::DuplicateAsset( Ref<Asset> asset )
	{
		auto dupedAsset = AssetManager::Get()->FindAsset( AssetManager::Get()->DuplicateAsset( asset ) );

		// Set a temporary name
		const std::string fileExt = asset->Path.extension().string();
		const auto count = GetFilenameCount( asset->Name );
		const std::string newName = std::format( "{0} ({1}){2}", asset->Name, count, fileExt );

		std::filesystem::path absPath = Project::GetActiveProject()->FilepathAbs( dupedAsset->Path.parent_path() / newName );
		dupedAsset->SetAbsolutePath( absPath );

		// Preform real filesystem copy
		// TODO: We may want to actually reserialise the asset again and not just do a copy.
		std::filesystem::copy_file( Project::GetActiveProject()->FilepathAbs( asset->Path ), absPath );

		// Find and rename
		UpdateFiles( true );
		FindAndRenameItem( dupedAsset->Name );
	}

	void ContentBrowserPanel::MoveItemToItem( ContentBrowserItem* pSrc, ContentBrowserItem* pDst )
	{
		ClearSelection();

		std::filesystem::path srcPath = pSrc->Path();
		std::filesystem::path dstPath = pDst->Path() / srcPath.filename();

		std::filesystem::rename( srcPath, dstPath );

		// Find and update the asset that is linked to this path.
		std::filesystem::path assetPath = std::filesystem::relative( srcPath, Project::GetActiveProject()->GetRootDir() );
		Ref<Asset> target = AssetManager::Get()->FindAsset( assetPath );
		target->SetAbsolutePath( dstPath );

		AssetManager::Get()->Save();

		// NB: No need to call UpdateFiles, the file watcher thread will get to it.
	}

	void ContentBrowserPanel::MoveItemToFolder( ContentBrowserItem* pSrc, const std::filesystem::path& rDst )
	{
		ClearSelection();

		std::filesystem::path srcPath = pSrc->Path();

		auto newPath = rDst / srcPath.filename();
		std::filesystem::rename( srcPath, newPath );

		if( auto asset = pSrc->GetAsset(); asset )
		{
			asset->SetAbsolutePath( newPath );
		}

		AssetManager::Get()->Save();
	}

	void ContentBrowserPanel::DrawCreateNewClassPopupModal()
	{
		ImGui::OpenPopup( "Create New Class##Create_Script" );

		if( ImGui::BeginPopupModal( "Create New Class##Create_Script", &m_OpenScriptsPopup, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize ) )
		{
			bool PopupModified = false;

			ImGui::BeginVertical( "##inputv" );
			ImGui::BeginHorizontal( "##inputh" );

			ImGui::Text( "Name:" );

			if( Auxiliary::InputText( "##newclassname", &m_NewClassName ) )
			{
				m_IllegalClassName = CheckIllegalClassName();
			}

			ImGui::EndHorizontal();

			if( m_IllegalClassName )
			{
				Auxiliary::DrawRedWarningBox( "Illegal class name!" );
			}

			ImGuiIO& rIO = ImGui::GetIO();
			const auto boldFont = rIO.Fonts->Fonts[ 1 ];

			if( m_IsSimpleClassLayout )
			{
				ImGui::PushFont( boldFont );
				ImGui::Text( "Choose a parent class (simple)" );
				ImGui::PopFont();

				const auto drawOptionButton = []( const char* pHeadingText, const char* pDesc ) -> bool
				{
					ImGui::PushID( pHeadingText );
					ImGui::Text( "%s", pHeadingText );
					ImGui::Text( "%s", pDesc );

					bool pressed = ImGui::Button( "Select" );

					ImGui::PopID();
					return pressed;
				};

				{
					if( drawOptionButton( "Default SClass", "A simple class that has reflection data tied to it." ) )
					{
						m_pSelectedMetadata = SObject::StaticClass();
						m_IsBlankFile = false;
					}
				}

				ImGui::Separator();

				{
					if( drawOptionButton( "Entity", "An entity that can be spawned into the world with custom behaviour defined in C++." ) )
					{
						m_pSelectedMetadata = Entity::StaticClass();
						m_IsBlankFile = false;
					}
				}

				ImGui::Separator();

				{
					if( drawOptionButton( "Character", "An entity that has the ability to walk, jump and sprint. A camera will be created if none is specified." ) )
					{
						m_pSelectedMetadata = Character::StaticClass();
						m_IsBlankFile = false;
					}
				}

				ImGui::Separator();

				{
					if( drawOptionButton( "Blank file", "An empty file." ) )
					{
						m_pSelectedMetadata = nullptr;
						m_IsBlankFile = true;
					}

					if( m_IsBlankFile )
					{
						ImGui::Text( "File Extension (without the .)" );
						Auxiliary::InputText( "##simpleblankclass", &m_BlankFileExtension );
					}
				}
				
				ImGui::Separator();
			}
			else
			{
				ImGui::PushFont( boldFont );
				ImGui::Text( "Choose a parent class" );
				ImGui::PopFont();

				if( ImGui::BeginListBox( "##classes", ImVec2( -FLT_MIN, 0.0f ) ) )
				{
					// Root Tree
					DrawClassHierarchy( "SObject", SObject::StaticClass() );

					ImGui::EndListBox();
				}
			}

			ImGui::EndVertical();

			ImGui::Checkbox( "Show simple class list", &m_IsSimpleClassLayout );

			Auxiliary::DisabledFlag disabled( m_NewClassName.empty() || ( !m_IsBlankFile && m_pSelectedMetadata == nullptr ) );

			ImGui::Separator();

			ImGui::Checkbox( "Hot reload after creation", &m_HotReloadAfterNewClass );
			ImGui::Checkbox( "Open IDE after creation", &m_OpenIDEAfterNewClass );

			ImGui::Separator();

			ImGui::BeginHorizontal( "##cncoptions" );

			if( ImGui::Button( "Create" ) )
			{
#if !defined(SAT_DIST)
				// Step 0: Create premake file if needed
				if( !Project::GetActiveProject()->HasPremakeFile() )
				{
					Project::GetActiveProject()->CreatePremakeFile();
				}

				// Step 0.5: Copy over C# files if needed
				Project::GetActiveProject()->TryCopyCSharpTargetFiles();

				if( m_IsBlankFile )
				{
					// If we are a blank file all we need to do is create the file.
					std::filesystem::path blankFilepath = m_CurrentPath / ( m_NewClassName + "." + m_BlankFileExtension );
					if( std::filesystem::exists( blankFilepath ) )
					{
						blankFilepath = m_CurrentPath / ( GetFilenameCount( m_NewClassName ) + "." + m_BlankFileExtension );
					}

					std::ofstream stream( blankFilepath );
					stream.close();

					// Rest for next opening.
					m_IsBlankFile = false;
				}
				else
				{
					// Step 1: Copy over the actual .cpp and .h files and amend the content.
					ClassTemplateFileHelper::CreateAndAmendTemplateFile( m_pSelectedMetadata, m_CurrentPath, m_NewClassName.c_str() );
				}

				// Step 2: Update or create the project files.
				if( Premake::Launch( Project::GetActiveProject()->GetRootDir(), L"premake5.lua", PREFERED_PREMAKE_ACTION_FOR_OS ) )
				{
					Application::Get()->DispatchEvent<SendEditorNotificationEvent>( "Updated project files with new source files." );
				}
				else
				{
					Application::Get()->DispatchEvent<SendEditorNotificationEvent>( "Unable to generate project files using Premake, you may manfully have to generate them!" );
				}

				// Step 3: Open IDE if needed.
				if( m_OpenIDEAfterNewClass )
				{
					std::filesystem::path headerPath = m_CurrentPath / m_NewClassName;
					headerPath.replace_extension( ".h" );
					Application::Get()->DispatchEvent<RequestOpenIDEEvent>( headerPath );
				}

				if( m_HotReloadAfterNewClass )
				{
					Application::Get()->DispatchEvent<Event>( EventType::HotReloadRequested, EC_Editor );
				}
				else
				{
					Application::Get()->DispatchEvent<SendEditorNotificationEvent>( "A hot reload or a recompile is needed for the class to be registered within the Game!" );
				}

				PopupModified = true;
				UpdateFiles( true );
#endif
			}

			disabled.Pop();

			if( ImGui::Button( "Cancel" ) )
			{
				PopupModified = true;
			}

			ImGui::EndHorizontal();

			if( PopupModified )
			{
				m_NewClassName = "";
				m_pSelectedMetadata = nullptr;
				// I like the idea of saving what the last choice was so for now we wont reset it.
//				m_OpenIDEAfterNewClass = false;
				m_OpenScriptsPopup = false;
				ImGui::CloseCurrentPopup();
			}

			ImGui::EndPopup();
		}
	}

	bool ContentBrowserPanel::CheckIllegalClassName()
	{
		if( m_NewClassName.empty() )
			return false;

		bool illegalClassName = false;

		// C++ forbids the use of a digit for the first character of a class.
		char& rFirstChar = m_NewClassName.front();
		illegalClassName = std::isdigit( rFirstChar );

		illegalClassName |= m_NewClassName.contains( ' ' );

		return illegalClassName;
	}

	void ContentBrowserPanel::HandleImportPopups()
	{
		// If we have a pending asset and if we do not have an import popup, we need to resolve that.
		if( !m_PendingAssetPathsToImport.empty() && !m_CurrentImportPopup )
		{
			// Resolve to get the current import popup.
			ResolveAssetImporterBasedOnExt( m_PendingAssetPathsToImport.front() );

			// Remove this asset from the queue.
			m_PendingAssetPathsToImport.erase( m_PendingAssetPathsToImport.begin() );
		}

		if( m_CurrentImportPopup )
		{
			// Is the popup fully initialised?
			if( m_CurrentImportPopup->IsReady() )
			{
				m_CurrentImportPopup->OnImGuiRender();

				// If we are no longer open we need to know what the state is
				// 
				// if we are modified then the asset was imported.
				// if no modifications are created then nothing happened.
				// if we failed we have errors.
				if( !m_CurrentImportPopup->IsOpen() )
				{
					switch( m_CurrentImportPopup->GetModificationState() )
					{
						case AssetImportModificationState::Failed: 
						{
							if( m_CurrentImportPopup->HasError() )
							{
								DrawErrorImportPopup();
							}
						} break;

						case AssetImportModificationState::Modified:
						{
							// Asset import popups do not save the asset manager.
							AssetManagerSerialiser ars;
							ars.Serialise();

							UpdateFiles( true );
						} [[fallthrough]];

						default:
						case AssetImportModificationState::NotModified:
						{
							// Check for errors (dbg)
							// If there is an error make sure you set the modified state to Failed.
							SAT_CORE_ASSERT( m_CurrentImportPopup->GetError() == AssetImportPopupError::None );

							m_CurrentImportPopup.reset();
						} break;
					}
				}
			}
			else
			{
				DrawNotReadyImportPopup();
			}
		}
	}

	void ContentBrowserPanel::HandleCreationPopup()
	{
		if( m_CurrentCreationPopup )
		{
			if( m_CurrentCreationPopup->IsOpen() )
			{
				m_CurrentCreationPopup->OnImGuiRender();

				// Check if we are still open after the render call...
				if( !m_CurrentCreationPopup->IsOpen() )
				{
					switch( m_CurrentCreationPopup->GetCreationState() )
					{
						case AssetCreationPopupState::Accepted:
						{
							// Asset import popups do not save the asset manager.
							AssetManagerSerialiser ars;
							ars.Serialise();
						} [[fallthrough]];

						default:
						case AssetCreationPopupState::Rejected:
						{
							m_CurrentCreationPopup.reset();
						} break;
					}
				}
			}
		}
	}

	void ContentBrowserPanel::ResolveAssetImporterBasedOnExt( const std::filesystem::path& rPath )
	{
		std::string extensionLower = rPath.extension().string();
		std::transform( extensionLower.begin(), extensionLower.end(), extensionLower.begin(), ::tolower );

		bool textureAssetImported = false;
		if( AssetExtensions::IsTexture( extensionLower ) )
		{
			m_CurrentImportPopup = std::make_shared<TextureSourceAssetImportPopup>( rPath, m_CurrentPath );
			m_CurrentImportPopup->Initialise();
		}

		// Meshes
		if( AssetExtensions::IsModel( extensionLower ) )
		{
			m_CurrentImportPopup = std::make_shared<MeshImportPopup>( rPath, m_CurrentPath );
			m_CurrentImportPopup->Initialise();
		}

		// Audio
		if( AssetExtensions::IsAudio( extensionLower ) )
		{
			m_CurrentImportPopup = std::make_shared<SoundImportPopup>( rPath, m_CurrentPath );
			m_CurrentImportPopup->Initialise();
		}

		// Font
		if( AssetExtensions::IsFont( extensionLower ) )
		{
			m_CurrentImportPopup = std::make_shared<FontImportPopup>( rPath, m_CurrentPath );
			m_CurrentImportPopup->Initialise();
		}

		// Still no import popup? means that we have an unknown extension (file type).
		if( !m_CurrentImportPopup && !textureAssetImported )
		{
			m_CurrentImportPopup = std::make_shared<UnknownImportPopup>( rPath );
			m_CurrentImportPopup->Initialise();
		}
	}

	void ContentBrowserPanel::OnAssetCreated_Accepted()
	{
		switch( m_CurrentCreationPopup->GetAssetType() )
		{
			case AssetType::Material:
			{
				const auto materialCreationPopup = std::dynamic_pointer_cast< MaterialAssetCreationPopup >( m_CurrentCreationPopup );

				const auto id = AssetManager::Get()->CreateAsset( AssetType::Material );
				auto asset = AssetManager::Get()->FindAsset( id );

				asset->SetAbsolutePath( m_CurrentCreationPopup->GetDestinationPath() );
				Ref<MaterialAsset> material = Ref<MaterialAsset>::Create( asset, nullptr, materialCreationPopup->GetShaderSource() );

				if( m_PendingMaterialCreationData.has_value() )
				{
					const auto& rCreationData = *m_PendingMaterialCreationData;
					Ref<TextureSourceAsset> tsa = AssetManager::Get()->GetAssetAs<TextureSourceAsset>( rCreationData.AlbedoTextureID );

					// So fucking bad....
					// but we need to wait for the texture to be loaded
					// and I don't want to make this code path even more
					// complex.
					//
					// Also, we can only create assets and modify 
					// m_Files on the main thread.
					//
					while( tsa->IsBeingLoaded() )
					{
						std::this_thread::yield();
					}

					material->SetAlbeoMap( tsa );

					// TODO: Maybe queue this on the 
					// render thread?
					material->ForceUpdate();

					m_PendingMaterialCreationData.reset();
				}

				MaterialAssetSerialiser mas;
				mas.Serialise( material );

				AssetManager::Get()->Save();

				UpdateFiles( true );
				FindAndRenameItem( asset->Name );
			} break;

			default:
				break;
		}
	}

	void ContentBrowserPanel::OnAssetCreated_Rejected()
	{
		switch( m_CurrentCreationPopup->GetAssetType() )
		{
			case AssetType::Material:
			{
				// Reset pending data if we have it.
				if( m_PendingMaterialCreationData.has_value() )
				{
					m_PendingMaterialCreationData.reset();
				}
			} break;

			default:
				break;
		}
	}

	void ContentBrowserPanel::OnAssetCreated_OnStateChange( AssetCreationPopupState state )
	{
		SAT_CORE_ASSERT( m_CurrentCreationPopup );

		switch( state )
		{
			case AssetCreationPopupState::Accepted:
			{
				OnAssetCreated_Accepted();
			} break;
			
			case AssetCreationPopupState::Rejected:
			{
				OnAssetCreated_Rejected();
			} break;
		
			default:
				break;
		}
	}

	void ContentBrowserPanel::UpdateFiles( bool clear /*= false */ )
	{
		// Use a mutex here because when we add a new file filewatch (m_Watcher) will always get to this function first so, allow filewatch it update files then when the main thread enters this function try to lock and wait.
		// We could tell filewatch to skip this file as it will be handled by this panel however this way always provides thread safety between filewatch and this panel.

		std::unique_lock<std::mutex> lock( s_UpdateFilesMutex, std::defer_lock );

		if( !lock.try_lock() )
		{
			// Wait until the other thread is completed.
			std::unique_lock<std::mutex> waitLock( s_UpdateFilesMutex );
			return;
		}

		if( clear )
			m_Files.clear();

		switch( m_ViewMode )
		{
			case CBViewMode::Assets:
				GetContentFiles( clear );
				break;

			case CBViewMode::Scripts:
				GetSourceFiles( clear );
				break;
		}

		SortFiles();
		UpdateFirstFolder();
	}

	void ContentBrowserPanel::ChangeDirectoryAndAddQuickAction( const std::filesystem::path& rPath )
	{
		AddQuickAction( m_CurrentPath, rPath );

		m_CurrentPath = rPath;
		m_ChangeDirectory = true;

		ClearSelection();
		m_Searching = false;
	}

	void ContentBrowserPanel::OnItemSelected( ContentBrowserItem* pItem, bool clicked )
	{
		if( pItem->IsDirectory() && clicked && !pItem->MultiSelected() )
		{
			const auto newPath = m_CurrentPath / pItem->Path();
			ChangeDirectoryAndAddQuickAction( newPath );
		}
		else
		{
			if( pItem->MultiSelected() )
			{
				m_MultiSelecting = true;

				m_SelectedItems.push_back( pItem );
			}
			else
			{
				m_MultiSelecting = false;

				ClearSelection();

				m_SelectedItems.push_back( pItem );
				pItem->Select();
			}
		}
	}

	void ContentBrowserPanel::DrawItemsClipped( std::vector<Ref<ContentBrowserItem>>& rList, ImVec2 size, float padding, int columnCount )
	{
		ImGuiListClipper clipper;
		clipper.Begin( ( int ) glm::ceil( ( float ) rList.size() / ( float ) columnCount ) );

		// TODO: This is slow
		//		 With 600+ items we start to see a frame drop.
		bool first = true;
		while( clipper.Step() )
		{
			auto Itr = rList.begin();
			// Go to clipper.DisplayStart
			if( !first )
			{
				std::advance( Itr, std::min( ( size_t ) clipper.DisplayStart * columnCount, rList.size() ) );
			}

			for( int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i )
			{
				int c{};

				for( c = 0; c < columnCount && Itr != rList.end(); ++c, ++Itr )
				{
					auto& rItem = *Itr;
					rItem->Draw( size, padding );

					// This happens if we rename a file as we then have to create the file cache again.
					if( !rItem )
						break;

					if( !rItem->IsSelected() )
					{
						// Is the item in the selection list if so and we are no longer selected then we need to remove it.
						if( const auto Itr = std::find( m_SelectedItems.begin(), m_SelectedItems.end(), rItem ); Itr != m_SelectedItems.end() )
						{
							rItem->Deselect();

							m_SelectedItems.erase( Itr );
						}
					}
				}

				if( first && c < columnCount )
				{
					// Use the extra columns if we didn't use them
					for( int extra = 0; extra < columnCount - c; ++extra )
					{
						ImGui::NextColumn();
					}
				}
			}

			first = false;
		}
	}

	void ContentBrowserPanel::OnKeyPressed( RubyKeyEvent& rEvent )
	{
		switch( rEvent.GetKeycode() )
		{
			// Select all items.
			case RubyKey_A:
			{
				// TODO: Not the best way, we should know if any items are being renamed or not, instead of having to count. 
				const auto numberOfItemsBeingRenamed = std::count_if( m_SelectedItems.begin(), m_SelectedItems.end(),
					[]( const auto& rItem )
				{
					return rItem->IsRenaming();
				} );

				if( ( rEvent.GetModifers() == RubyKey_LeftCtrl || rEvent.GetModifers() == RubyKey_RightCtrl ) && numberOfItemsBeingRenamed == 0 )
				{
					if( m_SelectedItems.capacity() < m_Files.size() )
						m_SelectedItems.reserve( m_Files.size() );

					for( auto& rItem : m_Files )
					{
						rItem->Select( true );
						m_SelectedItems.push_back( rItem );
					}
				}
			} break;

			case RubyKey_F2:
			{
				if( m_SelectedItems.size() )
				{
					Ref<ContentBrowserItem> mostRecentItem = m_SelectedItems.back();
					mostRecentItem->Rename();
				}
			} break;

			default:
				break;
		}
	}

	void ContentBrowserPanel::DrawItemsUnclipped( std::vector<Ref<ContentBrowserItem>>& rList, ImVec2 size, float padding )
	{
		for( auto& rItem : rList )
		{
			rItem->Draw( { size.x, size.y }, padding );

			// This happens if we rename a file as we then have to create the file cache again.
			if( !rItem )
				break;

			if( !rItem->IsSelected() )
			{
				// Is the item in the selection list if so and we are no longer selected then we need to remove it.
				if( const auto Itr = std::find( m_SelectedItems.begin(), m_SelectedItems.end(), rItem ); Itr != m_SelectedItems.end() )
				{
					rItem->Deselect();

					m_SelectedItems.erase( Itr );
				}
			}
		}

		m_RenderUnclipped = false;
	}

}

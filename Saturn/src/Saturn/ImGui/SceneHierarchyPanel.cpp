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
#include "SceneHierarchyPanel.h"

#include "ImGuiAuxiliary.h"
#include "EntitySelectionManager.h"
#include "EditorIcons.h"
#include "EditorEvents.h"

#include "Saturn/Core/App.h"

#include "Saturn/Vulkan/Mesh.h"

#include "Saturn/Scene/Entity.h"

#include "Saturn/Audio/AudioSystem.h"

#include "Saturn/Physics/PhysicsRigidBody.h"

#include "UndoRedo/GlobalUndoRedoGroup.h"
#include "UndoRedo/EntityUndoRedoActions.h"

#include "Saturn/AI/Navigation/NavBoundsEntity.h"
#include "Saturn/AI/AIAgentEntity.h"

#include "Saturn/GameFramework/SPropertyExtras.h"

//#include <imgui.h>
#include <imgui_internal.h>

namespace Saturn {

	SceneHierarchyPanel::SceneHierarchyPanel()
		: ImGuiWindow( "Scene Hierarchy" ), m_EditIcon( EditorIcons::GetIcon( "EditIcon" ) )
	{
	}

	SceneHierarchyPanel::SceneHierarchyPanel( const std::string& rWindowName )
		: ImGuiWindow( rWindowName ), m_EditIcon( EditorIcons::GetIcon( "EditIcon" ) )
	{
	}

	SceneHierarchyPanel::~SceneHierarchyPanel()
	{
		m_EditIcon = nullptr;
		m_CopyComponentData.Buffer.Free();
	}

	void SceneHierarchyPanel::SetContext( const Ref<Scene>& scene )
	{
		// Clear global selections if we change
		// make sure to do this before changing scene just in case the m_Context's ref count is one
		EntitySelectionManager::Get()->ClearSelection( m_Context.Get() );

		m_Context = scene;
	}

	void SceneHierarchyPanel::SetSelected( SharedPtr<Entity> entity )
	{
		EntitySelectionManager::Get()->Select( entity );

		// Set reason if we are the main SceneHierarchyPanel.
		if( !m_IsPrefabScene )
		{
			EntitySelectionManager::Get()->SetSelectionReason( ESR_SceneHierarchyPanel );
		}
	}

	void SceneHierarchyPanel::DrawEntities()
	{
		m_Context->Each( [&]( SharedPtr<Entity> entity )
			{
				if( !entity->HasParent() )
					DrawEntityNode( entity );
			} );
	}

	template<typename Ty>
	void SceneHierarchyPanel::DrawAddComponents( const char* pName, SharedPtr<Entity> entity )
	{
		auto selections = EntitySelectionManager::Get()->GetSelectionContexts( m_Context.Get() );
		if( !selections[ 0 ]->HasComponent<Ty>() )
		{
			if( ImGui::Button( pName ) )
			{
				selections[ 0 ]->AddComponent<Ty>();

				m_Context->MarkDirty();

				Ref<UndoRedoActionAddComponent<Ty>> action = Ref<UndoRedoActionAddComponent<Ty>>::Create( entity );
				GlobalUndoRedoGroup::Get()->AddAction( action, ( uint64_t ) entity->GetHandle() );

				ImGui::CloseCurrentPopup();
			}
		}
	}

	void SceneHierarchyPanel::OnImGuiRender()
	{
		ImGui::PushID( static_cast<int>( m_CustomID == 0 ? m_Context->ID : m_CustomID ) );

		ImGui::Begin( m_Name.c_str(), &m_Open );

		m_WindowFocused = ImGui::IsWindowFocused();

		if( m_Context )
		{	
			if( m_EntityTextFilter.DrawWithHint( "##schpanelfinder", "Search...", ImGui::GetContentRegionAvail().x ) )
				m_Searching = m_EntityTextFilter.IsActive();

			ImGui::Separator();

			DrawEntities();

			if( m_Context->IsEmptyScene() )
			{
				Auxiliary::ScopedStyleColor col( ImGuiCol_Text, ImGui::GetColorU32( ImGuiCol_TextDisabled ) );
				const ImVec2 textSize = ImGui::CalcTextSize( "Right click to add new a new entity." );

				ImGui::SetCursorPosX( ( ImGui::GetWindowWidth() - textSize.x ) * 0.5f );
				ImGui::Text( "Right click to add new a new entity." );
			}

			if( 
				ImGui::IsMouseDown( ImGuiMouseButton_Left ) && 
				ImGui::IsWindowHovered() && 
				!EntitySelectionManager::Get()->IsMultiSelecting() )
			{
				EntitySelectionManager::Get()->ClearSelection( m_Context.Get() );
			}

			const auto selections = EntitySelectionManager::Get()->GetSelectionContexts( m_Context.Get() );

			if( ImGui::BeginPopupContextWindow( 0, ImGuiPopupFlags_MouseButtonRight ) )
			{
				Auxiliary::DisabledFlag disabledIfReadOnly( m_IsReadOnly );

				// For Prefab Hierarchies we cannot have two entities that are the root,
				// only one entity can be the root.
				// so the only possible way to create an entity is to select another one first
				// and then create it as a child.
				if( !m_IsPrefabScene )
				{
					PopupContextMenuNormal();
				}
				else
				{
					ImGui::Text( "A prefab scene can only have one root entity. So to create a new entity select the root entity and create it as a child." );
				}

				if( selections.size() )
				{
					ImGui::Separator();

					SelectedEntityPopup();
				}

				disabledIfReadOnly.Pop();

				ImGui::EndPopup();
			}

			const std::string name = "Inspector##" + m_Name;
			ImGui::Begin( name.c_str(), nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse );

			if( selections.size() )
			{
				DrawComponents( selections.back() );
			}
			else
			{
				Auxiliary::ScopedStyleColor col( ImGuiCol_Text, ImGui::GetColorU32( ImGuiCol_TextDisabled ) );
				const ImVec2 textSize = ImGui::CalcTextSize( "Click to select an entity." );
				ImGui::SetCursorPos( ImVec2( ( ImGui::GetWindowSize() - textSize ) * 0.5f ) );
				ImGui::Text( "Click to select an entity." );
			}

			ImGui::End();
		}

		ImGui::End();

		if( Input::Get().KeyPressed( RubyKey_LeftCtrl ) || Input::Get().KeyPressed( RubyKey_RightCtrl ) )
		{
			EntitySelectionManager::Get()->EnableMultiSelection();
		}
		else
		{
			EntitySelectionManager::Get()->DisableMultiSelection();
		}

		ImGui::PopID();
	}

	void SceneHierarchyPanel::SelectedEntityPopup()
	{
		SharedPtr<Entity> mostRecentSelection = EntitySelectionManager::Get()->GetSelectionContexts( m_Context.Get() ).back();

		if( ImGui::MenuItem( "Create Empty Entity as child" ) )
		{
			SharedPtr<Entity> child = m_Context->CreateEntity( "Unnamed Entity" );
			
			if( mostRecentSelection )
			{
				mostRecentSelection->GetComponent<RelationshipComponent>().ChildrenID.push_back( child->GetUUID() );
				child->SetParent( mostRecentSelection->GetUUID() );
				
				if( m_IsPrefabScene )
				{
					auto& rPrefabComponent = child->AddComponent<PrefabComponent>();
					rPrefabComponent.AssetID = mostRecentSelection->GetComponent<PrefabComponent>().AssetID;
				}
			}

			SetSelected( child );

			m_Context->MarkDirty();
		}

		if( ImGui::MenuItem( "Create same Class type entity as child" ) )
		{
			CreateEntityParameters cep;
			cep.Parent = mostRecentSelection;
			cep.pClass = const_cast< SClass* >( mostRecentSelection->GetClass() );

			SharedPtr<Entity> child = m_Context->CreateEntity( cep );

			if( m_IsPrefabScene )
			{
				auto& rPrefabComponent = child->AddComponent<PrefabComponent>();
				rPrefabComponent.AssetID = mostRecentSelection->GetComponent<PrefabComponent>().AssetID;
			}

			SetSelected( child );

			m_Context->MarkDirty();
		}

		if( ImGui::MenuItem( "Hide" ) )
		{
			for( auto& rEntity : EntitySelectionManager::Get()->GetSelectionContexts( m_Context.Get() ) )
			{
				rEntity->Hide();
			}
		}

		if( ImGui::MenuItem( "Show" ) )
		{
			for( auto& rEntity : EntitySelectionManager::Get()->GetSelectionContexts( m_Context.Get() ) )
			{
				rEntity->Show();
			}
		}

		if( ImGui::MenuItem( "Copy entity ID(s)" ) )
		{
			std::string text;
			for( auto& rEntity : EntitySelectionManager::Get()->GetSelectionContexts( m_Context.Get() ) )
			{
				text += std::format( "{} ", ( uint64_t ) rEntity->GetUUID() );
			}

			ImGui::SetClipboardText( text.c_str() );
		}

		// Only add to most recent selection.
		if( mostRecentSelection && mostRecentSelection->HasComponent<PrefabComponent>() )
		{
			if( ImGui::MenuItem( "Update Prefab" ) )
			{
				Application::Get()->DispatchEvent<OnPrefabModifiedEvent>( mostRecentSelection->GetComponent<PrefabComponent>().AssetID );
			}
		}
	}

	void SceneHierarchyPanel::PopupContextMenuNormal()
	{
		if( ImGui::MenuItem( "Create Empty Entity" ) )
		{
			SetSelected( m_Context->CreateEntity( "Unnamed Entity" ) );
			m_Context->MarkDirty();
		}

		const auto directionalLights = m_Context->m_Registry.view<DirectionalLightComponent>();
		if( directionalLights.empty() )
		{
			if( ImGui::MenuItem( "Directional Light" ) )
			{
				SharedPtr<Entity> entity = m_Context->CreateEntity( "Directional Light" );

				entity->AddComponent<DirectionalLightComponent>();
				entity->GetComponent<TransformComponent>().SetRotationInDeg( glm::vec3( 80.0f, 10.0f, 0.0f ) );

				SetSelected( entity );
				m_Context->MarkDirty();
			}
		}

		const auto SkylightComponents = m_Context->m_Registry.view<SkylightComponent>();
		if( SkylightComponents.empty() )
		{
			if( ImGui::MenuItem( "Skylight" ) )
			{
				auto entity = m_Context->CreateEntity( "Skylight" );
				entity->AddComponent<SkylightComponent>();

				// Defaults
				Application::Get()->DispatchEvent<SkylightEntityModifiedEvent>( glm::vec3{ 2.0f, 0.0f, 0.0f } );

				SetSelected( entity );
				m_Context->MarkDirty();
			}
		}

		const auto navBounds = m_Context->m_Registry.view<NavigationMeshSpecificationComponent>();
		if( navBounds.empty() )
		{
			if( ImGui::MenuItem( "Create Navigation Bounds" ) )
			{
				auto navEntity = m_Context->CreateEntityFromClass<NavBoundsEntity>( "Navigation Bounds" );
				navEntity->GatherGeometryAndBuild();

				SetSelected( navEntity );
				m_Context->MarkDirty(); 
			}
		}

		if( ImGui::MenuItem( "Create AI Agent" ) )
		{
			const auto agent = m_Context->CreateEntityFromClass<AIAgentEntity>( "AI Agent" );

			SetSelected( agent );
			m_Context->MarkDirty();
		}
	}

	void SceneHierarchyPanel::DrawComponents( SharedPtr<Entity> entity )
	{
		auto selections = EntitySelectionManager::Get()->GetSelectionContexts( m_Context.Get() );

		DrawEntityComponents( selections[ 0 ] );

		{
			if( ImGui::Button( "Add Component" ) )
				ImGui::OpenPopup( "AddComponentPanel" );
		}

		if( ImGui::BeginPopup( "AddComponentPanel" ) )
		{
			DrawAddComponents<StaticMeshComponent>( "Static Mesh", selections[ 0 ] );

			DrawAddComponents<SkeletalMeshComponent>( "Skeletal Mesh", selections[ 0 ] );

			DrawAddComponents<CameraComponent>( "Camera", selections[ 0 ] );

			DrawAddComponents<PointLightComponent>( "Point Light", selections[ 0 ] );

			DrawAddComponents<DirectionalLightComponent>( "Directional Light", selections[ 0 ] );

			DrawAddComponents<BoxColliderComponent>( "Box Collider", selections[ 0 ] );
			DrawAddComponents<SphereColliderComponent>( "Sphere Collider", selections[ 0 ] );
			DrawAddComponents<CapsuleColliderComponent>( "Capsule Collider", selections[ 0 ] );

			DrawAddComponents<RigidbodyComponent>( "Rigidbody", selections[ 0 ] );

			DrawAddComponents<CharacterMovementComponent>( "Character Movement", selections[ 0 ] );

			DrawAddComponents<BillboardComponent>( "Billboard", selections[ 0 ] );

			DrawAddComponents<AudioPlayerComponent>( "Audio Player", selections[ 0 ] );
			
			DrawAddComponents<AudioListenerComponent>( "Audio Listener", selections[ 0 ] );

			// Kept in place just in case the user removes this component by accident.
			// TODO: This component could be made non removable.
			if( entity->GetClass() == AIAgentEntity::StaticClass() )
			{
				DrawAddComponents<BehaviourTreeComponent>( "Behaviour Tree", selections[ 0 ] );
			}

			DrawAddComponents<TextComponent>( "Text", selections[ 0 ] );
			
			DrawAddComponents<CameraShakeComponent>( "Camera Shake", selections[ 0 ] );

			ImGui::EndPopup();
		}
	}

	void SceneHierarchyPanel::DrawEntityNode( SharedPtr<Entity> entity )
	{
		if( entity->HasComponent<TagComponent>() )
		{
			const auto& rTag = entity->GetComponent<TagComponent>().Tag;
			const bool isPrefab = entity->HasComponent<PrefabComponent>();

			if( m_Searching && !m_EntityTextFilter.PassFilter( rTag.c_str() ) )
				return;

			ImGuiTreeNodeFlags Flags = /*ImGuiTreeNodeFlags_OpenOnArrow |*/ ImGuiTreeNodeFlags_SpanAvailWidth;
			EntitySelectionManager::Get()->IsSelected( entity ) ? Flags |= ImGuiTreeNodeFlags_Selected : 0;

			bool Clicked;

			if( isPrefab )
				ImGui::PushStyleColor( ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4( IM_COL32( 255, 179, 0, 255 ) ) );

			Clicked = ImGui::TreeNodeEx( (void*)entity.Get(), Flags, "%s", rTag.c_str() );
			
			if( isPrefab )
				ImGui::PopStyleColor();

			if( ImGui::IsItemClicked( ImGuiMouseButton_Left ) || ImGui::IsItemClicked( ImGuiMouseButton_Right ) )
			{
				SetSelected( entity );
			}

			if( ImGui::BeginItemTooltip() )
			{
				ImGui::BeginHorizontal( (void*)entity.Get() );
				ImGui::Text( "%s | %s", rTag.c_str(), entity->GetClass()->GetName().c_str() );
				ImGui::Spring();
				ImGui::Text( "ECS Handle: %i", entity->GetHandle() );
				ImGui::Spring();
				ImGui::EndHorizontal();

				ImGui::EndTooltip();
			}

			if( !m_IsReadOnly && ImGui::BeginDragDropSource( ImGuiDragDropFlags_SourceAllowNullID ) )
			{
				ImGui::Text( "%s", rTag.c_str() );

				const void* pData = entity.Get();
				ImGui::SetDragDropPayload( "ENTITY_PARENT_SCHPANEL", &pData, sizeof( uintptr_t ), ImGuiCond_Once );

				ImGui::EndDragDropSource();
			}

			if( ImGui::BeginDragDropTarget() )
			{
				const ImGuiPayload* pPayload = ImGui::AcceptDragDropPayload( "ENTITY_PARENT_SCHPANEL" );
				if( pPayload )
				{
					Entity* pTargetEntity = *(Entity**)pPayload->Data;
					SharedPtr<Entity> previousParent = m_Context->FindEntityByID( pTargetEntity->GetParent() );

					bool ParentToParent = false;
					for( const auto& child : pTargetEntity->GetChildren() )
					{
						// If the user is trying to make an entity a child of one of it's own children
						// we must prevent it to stop a cyclic relationship being formed.
						// 
						// basically, in the editor if we try to move the parent to it's child it will create a cyclic relationship, in the future we should handle this case properly!
						if( child == entity->GetUUID() )
						{
							ParentToParent = true;
							break;
						}
					}

					if( !ParentToParent )
					{
						// Remove target entity from it's parent, replaced with new parent.
						if( previousParent )
						{
							auto& rChildren = previousParent->GetChildren();
							rChildren.erase( std::remove( rChildren.begin(), rChildren.end(), pTargetEntity->GetComponent<IdComponent>().ID ), rChildren.end() );
						}

						pTargetEntity->SetParent( entity->GetComponent<IdComponent>().ID );

						auto& rChildren = entity->GetChildren();
						rChildren.push_back( pTargetEntity->GetComponent<IdComponent>().ID );
					}
				}

				ImGui::EndDragDropTarget();
			}

			if( Clicked ) 
			{
				for ( auto& child : entity->GetChildren() )
				{
					SharedPtr<Entity> e = m_Context->FindEntityByID( child );
					if( e )
						DrawEntityNode( e );
				}

				ImGui::TreePop();
			}
		}
	}

	void SceneHierarchyPanel::DrawEntityProperties( SharedPtr<Entity> entity ) 
	{
		ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_AllowItemOverlap;

		const bool hasProps = entity->GetClass()->GetPropertyCount() > 0;

		if( hasProps )
			flags |= ImGuiTreeNodeFlags_DefaultOpen;

		// Draw properties
		if( ImGui::TreeNodeEx( ( void* )entity.Get(), flags, "Properties" ) )
		{
			if( hasProps )
			{
				const auto propCount = entity->GetClass()->GetPropertyCount();
				auto properties = entity->GetClass()->GetProperties();

				for( int i = 0; i < propCount; ++i )
				{
					SPropertyEditor* pProperty = ( SPropertyEditor* ) properties[ i ];
					const std::string name = pProperty->GetName();

					Auxiliary::DisabledFlag disabledIfPropIsReadOnly( pProperty->IsFlagSet( SPropertyFlags_ReadOnlyInEditor ) );
					switch( pProperty->GetType() )
					{
						case SPropertyType::Float:
						{
							float temporaryValue = pProperty->Read<SPropertyType::Float>( entity.Get() );

							if( Auxiliary::DrawFloatControl( name, temporaryValue ) )
								pProperty->SetProperty( entity.Get(), temporaryValue );
						} break;

						case SPropertyType::Int8:
						{
							auto temporaryValue = pProperty->Read<SPropertyType::Int8>( entity.Get() );
							if( Auxiliary::DrawInt8Control( name, temporaryValue, INT8_MIN, INT8_MAX ) )
								pProperty->SetProperty( entity.Get(), temporaryValue );
						} break;

						case SPropertyType::Int16:
						{
							auto temporaryValue = pProperty->Read<SPropertyType::Int16>( entity.Get() );
							if( Auxiliary::DrawInt16Control( name, temporaryValue, INT16_MIN, INT16_MAX ) )
								pProperty->SetProperty( entity.Get(), temporaryValue );
						} break;

						case SPropertyType::Int32:
						{
							auto temporaryValue = pProperty->Read<SPropertyType::Int32>( entity.Get() );
							if( Auxiliary::DrawIntControl( name, temporaryValue, INT32_MIN, INT32_MAX ) )
								pProperty->SetProperty( entity.Get(), temporaryValue );
						} break;

						case SPropertyType::Int64:
						{
							auto temporaryValue = pProperty->Read<SPropertyType::Int64>( entity.Get() );
							if( Auxiliary::DrawInt64Control( name, temporaryValue, INT64_MIN, INT64_MAX ) )
								pProperty->SetProperty( entity.Get(), temporaryValue );
						} break;

						case SPropertyType::Uint8:
						{
							auto temporaryValue = pProperty->Read<SPropertyType::Uint8>( entity.Get() );
							if( Auxiliary::DrawUInt8Control( name, temporaryValue, 0u, UINT8_MAX ) )
								pProperty->SetProperty( entity.Get(), temporaryValue );
						} break;

						case SPropertyType::Uint16:
						{
							auto temporaryValue = pProperty->Read<SPropertyType::Uint16>( entity.Get() );
							if( Auxiliary::DrawUInt16Control( name, temporaryValue, 0u, UINT16_MAX ) )
								pProperty->SetProperty( entity.Get(), temporaryValue );
						} break;

						case SPropertyType::Uint32:
						{
							auto temporaryValue = pProperty->Read<SPropertyType::Uint32>( entity.Get() );
							if( Auxiliary::DrawUInt32Control( name, temporaryValue, 0u, UINT32_MAX ) )
								pProperty->SetProperty( entity.Get(), temporaryValue );
						} break;

						case SPropertyType::Uint64:
						{
							auto temporaryValue = pProperty->Read<SPropertyType::Uint64>( entity.Get() );
							if( Auxiliary::DrawUInt64Control( name, temporaryValue, 0llu, UINT64_MAX ) )
								pProperty->SetProperty( entity.Get(), temporaryValue );
						} break;

						case SPropertyType::Double:
						{
							auto temporaryValue = pProperty->Read<SPropertyType::Double>( entity.Get() );
							if( Auxiliary::DrawDoubleControl( name, temporaryValue ) )
								pProperty->SetProperty( entity.Get(), temporaryValue );
						} break;

						case SPropertyType::Vector2:
						{
							glm::vec2 value = pProperty->Read<SPropertyType::Vector2>( entity.Get() );

							if( Auxiliary::DrawVec2Control( name, value, 0.0f, true, 125.0f ) )
								pProperty->SetProperty( entity.Get(), value );
						} break;

						case SPropertyType::Vector3:
						{
							glm::vec3 value = pProperty->Read<SPropertyType::Vector3>( entity.Get() );

							if( Auxiliary::DrawVec3Control( name, value, 0.0f, true, 125.0f ) )
								pProperty->SetProperty( entity.Get(), value );
						} break;

						case SPropertyType::EntityType:
						{
							SharedPtr<Entity>& entityFromProp = pProperty->Read<SPropertyType::EntityType>( entity.Get() );

							ImGui::PushID( name.c_str() );

							ImGui::Columns( 2 );
							ImGui::SetColumnWidth( 0, 125.0f );
							ImGui::Text( "%s", name.c_str() );
							ImGui::NextColumn();

							ImGui::PushMultiItemsWidths( 1, ImGui::CalcItemWidth() );
							ImGui::PushStyleVar( ImGuiStyleVar_ItemSpacing, ImVec2{ 0, 0 } );

							if( Auxiliary::ImageButton( EditorIcons::GetIcon( "Inspect" ), { 24.0f, 24.0f } ) )
							{
								m_OpenEntityFinderPopup = true;
							}

							ImGui::SameLine();
							ImGui::Text( "%s", !entityFromProp ? " <no class set>" : entityFromProp->GetName().c_str() );

							ImGui::PopItemWidth();
							ImGui::PopStyleVar();

							ImGui::Columns( 1 );

							ImGui::PopID();

							if( m_OpenEntityFinderPopup )
							{
								ImGui::OpenPopup( "EntityFinderPopup" );

								ImGui::SetNextWindowSize( { 250.0f, 0.0f } );
								if( ImGui::BeginPopup( "EntityFinderPopup", ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize ) )
								{
									bool PopupModified = false;

									if( ImGui::BeginListBox( "##ENTITYLIST", ImVec2( -FLT_MIN, 0.0f ) ) )
									{
										bool Selected = false;

										m_Context->Each( [ & ]( SharedPtr<Entity>& rEntity )
										{
											if( ImGui::Selectable( rEntity->GetComponent<TagComponent>().Tag.c_str(), &Selected ) )
											{
												pProperty->SetProperty( entity.Get(), rEntity );
												PopupModified = true;
											}
										} );

										if( Selected )
											ImGui::SetItemDefaultFocus();

										ImGui::EndListBox();
									}

									if( PopupModified )
									{
										ImGui::CloseCurrentPopup();
										m_OpenEntityFinderPopup = false;
									}

									ImGui::EndPopup();
								}
							}
						} break;

						case SPropertyType::Asset:
						{
							SAssetProperty* pAssetProperty = dynamic_cast< SAssetProperty* >( pProperty );
							if( pAssetProperty )
							{
								ImGui::Text( "%s", pAssetProperty->GetName().c_str() );

								ImGui::SameLine();

								bool open = false;
								if( Auxiliary::ImageButton( EditorIcons::GetIcon( "Inspect" ), ImVec2( 24.0f, 24.0f ) ) )
								{
									open = !open;
									m_CurrentFinderType = pAssetProperty->GetAssetType();
								
									m_CurrentAssetID = pAssetProperty->GetProperty( entity.Get() );
								}

								ImGui::SameLine();

								std::string idStr = std::to_string( m_CurrentAssetID == 0 ? pAssetProperty->GetProperty( entity.Get() ) : ( uint64_t ) m_CurrentAssetID );
								Auxiliary::InputText( "##assetid", &idStr, ImGuiInputTextFlags_ReadOnly );

								if( ImGui::BeginItemTooltip() )
								{
									Ref<Asset> asset = AssetManager::Get()->FindAsset( m_CurrentAssetID );
									if( asset )
									{
										ImGui::Text( "%s", asset->Name );
									}
									else
									{
										ImGui::TextColored( ImVec4{ 1.0F, 0.0F, 0.0F, 1.0F }, "Unable to find Asset" );
									}

									ImGui::EndTooltip();
								}

								if( Auxiliary::DrawAssetFinder( m_CurrentFinderType, &open, m_CurrentAssetID ) )
								{
									pAssetProperty->SetProperty( entity.Get(), ( uint64_t ) m_CurrentAssetID );
								}
							}
						} break;

						case SPropertyType::Bool:
						{
							bool value = pProperty->Read<SPropertyType::Bool>( entity.Get() );

							if( Auxiliary::DrawBoolControl( name, value, true, 125.0f ) )
								pProperty->SetProperty( entity.Get(), value );
						} break;

						default:
						{
							ImGui::Text( "This type cannot be displayed... %s", SPropertyTypeToStringInNamespace( pProperty->GetType() ).c_str() );
						} break;
					}
					disabledIfPropIsReadOnly.Pop();
				}
			}

			ImGui::TreePop();
		}

		ImGui::Separator();
	} 

	void SceneHierarchyPanel::DrawEntityComponents( SharedPtr<Entity> entity )
	{
		const auto& id = entity->GetComponent<IdComponent>().ID;

		Auxiliary::Image( m_EditIcon, ImVec2( 24.0f, 24.0f ) );

		ImGui::SameLine();
		
		// I'm not going to make this disabled when ReadOnly because I like the idea of temporarily setting
		// the visibility of an entity.
		if( Auxiliary::ImageButton( entity->IsVisible() ? EditorIcons::GetIcon( "Visible" ) : EditorIcons::GetIcon( "Hidden" ), ImVec2( 24.0f, 24.0f ) ) ) 
		{
			entity->ShowOrHide();
		}

		ImGui::SameLine();

		// TODO: We really don't need to check this as entities will always have a tag.
		const ImVec2 contentRegionAvailable = ImGui::GetContentRegionAvail();
		if( entity->HasComponent<TagComponent>() )
		{
			auto& tag = entity->GetComponent<TagComponent>().Tag;
			char buffer[ 256 ];
			std::memset( buffer, 0, 256 );
			std::memcpy( buffer, tag.c_str(), tag.length() );

			ImGui::PushItemWidth( contentRegionAvailable.x - ImGui::GetStyle().FramePadding.x );
			if( ImGui::InputText( "##Tag", buffer, 256 ) )
			{
				std::string newChar( buffer );
				tag = newChar;

				Ref<UndoRedoActionModifyString> action = Ref<UndoRedoActionModifyString>::Create( "Modify Entity Tag", &tag, tag, newChar );

				GlobalUndoRedoGroup::Get()->AddAction( action, ( uint64_t ) entity->GetHandle() );
				m_Context->MarkDirty();
			}
			ImGui::PopItemWidth();
		}

		// Draw ID and entity class type.
		{
			// ID
			ImGui::TextDisabled( "%" PRIu64, ( uint64_t ) id );

			ImGui::SameLine();
			ImGui::TextDisabled( "%s", entity->GetClass()->GetName().c_str() );

			if( entity->HasComponent<PrefabComponent>() )
			{
				ImGui::SameLine();
				ImGui::TextDisabled( "Class Instance (Prefab)" );
			}
		}

		DrawEntityProperties( entity );

		//////////////////////////////////////////////////////////////////////////
		// Components

		DrawComponent<BoneAttachmentInfoComponent>( "BoneAttachment", entity, 
			[ & ]( BoneAttachmentInfoComponent& ba )
		{
			ImGui::Columns( 2 );
			// Arbitrary numbers...
			ImGui::SetColumnWidth( 0, 100.0f );
			ImGui::SetColumnWidth( 1, 300.0f );
			ImGui::Text( "Attachment Name" );
			ImGui::NextColumn();
			ImGui::PushItemWidth( -1.0f );

			{
				Auxiliary::ScopedDisabledFlag disabled( true );
				Auxiliary::InputText( "##meshfilepath", &ba.AttachmentName, ImGuiInputTextFlags_ReadOnly );
			}
		} );

		DrawComponent<PrefabComponent>( "Prefab", entity, [ & ]( PrefabComponent& pc )
		{
			ImGui::Columns( 2 );
			// Arbitrary numbers...
			ImGui::SetColumnWidth( 0, 100.0f );
			ImGui::SetColumnWidth( 1, 300.0f );
			ImGui::Text( "Prefab ID" );
			ImGui::NextColumn();
			ImGui::PushItemWidth( -1.0f );

			{
				Auxiliary::ScopedDisabledFlag disabled( true );
				std::string id = std::to_string( pc.AssetID );
				Auxiliary::InputText( "##meshfilepath", &id, ImGuiInputTextFlags_ReadOnly );
			}

			if( ImGui::BeginItemTooltip() )
			{
				const Ref<Asset> prefabAsset = AssetManager::Get()->FindAsset( pc.AssetID );
				if( prefabAsset )
				{
					ImGui::Text( "Prefab: %s", prefabAsset->Name.c_str() );
				}

				ImGui::EndTooltip();
			}

			ImGui::NextColumn();

			{
				Auxiliary::ScopedDisabledFlag disabled( true );
				Auxiliary::DrawBoolControl( "Modified", pc.Modified );
			}

			ImGui::SeparatorText( "Flags" );

			const auto drawFlagControl = [&]( const char* pFlagName, PrefabUpdateFlags flagBit, bool clearAll = false ) 
			{
				bool tempValue = pc.Flags & flagBit;
				if( Auxiliary::DrawBoolControl( pFlagName, tempValue ) )
				{
					if( tempValue )
					{
						clearAll ? pc.Flags = flagBit : pc.Flags |= flagBit;
					}
					else
					{
						pc.Flags &= ~flagBit;
					}
				}
			};

			drawFlagControl( "Do not add removed components", PrefabUpdateFlag_DoNotAddRemovedComponents );
			drawFlagControl( "Do not add components", PrefabUpdateFlag_DoNotAddAddedComponents );
			drawFlagControl( "Ignore all changes", PrefabUpdateFlag_IgnoreEverything, true );
		} );

		DrawComponent<TransformComponent>( "Transform", entity, [&]( auto& tc )
		{
			bool modified = false;

			auto oldTranslation = tc.Position;
			if( Auxiliary::DrawVec3Control( "Translation", tc.Position ) ) 
			{
				modified |= true;

				Ref<UndoRedoActionModifyVec3> action = Ref<UndoRedoActionModifyVec3>::Create( "Modify Entity Translation", &tc.Position, oldTranslation, tc.Position );
				GlobalUndoRedoGroup::Get()->AddAction( action, ( uint64_t ) entity->GetHandle() );
			}

			glm::vec3 rotationEuler = glm::degrees( tc.GetRotationEuler() );
			if( Auxiliary::DrawVec3Control( "Rotation", rotationEuler ) ) 
			{
				modified |= true;

				tc.SetRotation( glm::radians( rotationEuler ) );
			}

			auto oldScale = tc.Scale;
			if( Auxiliary::DrawVec3Control( "Scale", tc.Scale, 1.0f ) ) 
			{
				modified |= true;

				Ref<UndoRedoActionModifyVec3> action = Ref<UndoRedoActionModifyVec3>::Create( "Modify Entity Scale", &tc.Scale, oldScale, tc.Scale );
				GlobalUndoRedoGroup::Get()->AddAction( action, ( uint64_t ) entity->GetHandle() );
			}

			if( modified )
			{
				m_Context->MarkDirty();
			
				if( m_Context->GetNavBoundsEntity() == entity )
				{
					m_Context->GetNavBoundsEntity()->SetAABB( tc.Position, tc.Scale );
					m_Context->GetNavBoundsEntity()->MarkDirty();
				}
			}
		} );

		DrawComponent<StaticMeshComponent>( "Static Mesh", entity, [&]( StaticMeshComponent& mc )
		{
			bool modified = false;
			bool open = false;
			static uint32_t s_CurrentIndex = 0;

			ImGui::Columns( 3 );
			// Arbitrary numbers...
			ImGui::SetColumnWidth( 0, 100.0f );
			ImGui::SetColumnWidth( 1, 300.0f );
			ImGui::SetColumnWidth( 2, 40.0f );
			ImGui::Text( "File Path" );
			ImGui::NextColumn();
			ImGui::PushItemWidth( -1.0f );

			if( Auxiliary::ImageButton( EditorIcons::GetIcon( "Inspect" ), ImVec2( 24.0f, 24.0f ) ) )
			{
				open = !open;
				m_CurrentFinderType = AssetType::StaticMesh;

				if( mc.Mesh )
					m_CurrentAssetID = mc.Mesh->ID;
			}

			ImGui::SameLine();

			if( mc.Mesh )
				Auxiliary::InputText( "##meshfilepath", &mc.Mesh->Name, ImGuiInputTextFlags_ReadOnly );
			else
				ImGui::InputText( "##meshfilepath", ( char* ) "", 1, ImGuiInputTextFlags_ReadOnly );

			if( mc.Mesh ) 
			{
				if( Auxiliary::TreeNode( "Materials" ) )
				{
					int i = 0;
					for( auto& rAsset : mc.MaterialRegistry->GetMaterialAssets() )
					{
						ImGui::PushID( i );

						const std::string name = rAsset->Name.empty() ? rAsset->GetMaterialName() : rAsset->Name;
						if( ImGui::Button( name.c_str() ) )
						{
							m_CurrentFinderType = AssetType::Material;
							open = !open;
							s_CurrentIndex = i;
						}

						if( mc.MaterialRegistry->HasOverrides( i ) )
						{
							ImGui::SameLine();

							if( ImGui::SmallButton( "x" ) )
							{
								mc.MaterialRegistry->ResetMaterial( i, mc.Mesh->GetMaterialRegistry() );
								modified |= true;
							}
						}

						ImGui::PopID();
						++i;
					}

					Auxiliary::EndTreeNode();
				}
			}

			if( Auxiliary::DrawAssetFinder( m_CurrentFinderType, &open, m_CurrentAssetID ) )
			{
				if( m_CurrentFinderType == AssetType::StaticMesh )
				{
					mc.Mesh = AssetManager::Get()->GetAssetAs<StaticMesh>( m_CurrentAssetID );

					mc.MaterialRegistry = nullptr;
					mc.MaterialRegistry = Ref<MaterialRegistry>::Create( mc.Mesh );
				}
				else if( m_CurrentFinderType == AssetType::Material )
				{
					// Don't update pure dependencies here because pure dependencies are only for assets and this change is local to this material registry
					mc.MaterialRegistry->SetMaterial( s_CurrentIndex, m_CurrentAssetID );
				}

				modified = true;
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();

			if( modified ) m_Context->MarkDirty();
		} );

		DrawComponent<SkeletalMeshComponent>( "Skeletal Mesh", entity, [ & ]( SkeletalMeshComponent& mc )
		{
			bool modified = false;
			bool open = false;
			static uint32_t s_CurrentIndex = 0;

			ImGui::Columns( 3 );
			ImGui::SetColumnWidth( 0, 100.0f );
			ImGui::SetColumnWidth( 1, 300.0f );
			ImGui::SetColumnWidth( 2, 40.0f );
			ImGui::Text( "File Path" );
			ImGui::NextColumn();
			ImGui::PushItemWidth( -1.0f );

			if( Auxiliary::ImageButton( EditorIcons::GetIcon( "Inspect" ), ImVec2( 24.0f, 24.0f ) ) )
			{
				open = !open;
				m_CurrentFinderType = AssetType::SkeletalMesh;

				if( mc.Mesh )
					m_CurrentAssetID = mc.Mesh->ID;
			}

			ImGui::SameLine();

			if( mc.Mesh )
				Auxiliary::InputText( "##meshfilepath", &mc.Mesh->Name, ImGuiInputTextFlags_ReadOnly );
			else
				ImGui::InputText( "##meshfilepath", ( char* ) "", 1, ImGuiInputTextFlags_ReadOnly );

			if( mc.Mesh )
			{
				if( Auxiliary::TreeNode( "Materials" ) )
				{
					uint32_t i = 0;
					for( auto& rAsset : mc.MaterialRegistry->GetMaterialAssets() )
					{
						ImGui::PushID( i );

						std::string name = rAsset->Name.empty() ? rAsset->GetMaterialName() : rAsset->Name;
						name += std::format( "##{}", i );

						if( ImGui::Button( name.c_str() ) )
						{
							m_CurrentFinderType = AssetType::Material;
							open = !open;
							s_CurrentIndex = i;
						}

						if( mc.MaterialRegistry->HasOverrides( i ) )
						{
							ImGui::SameLine();

							if( ImGui::SmallButton( "x" ) )
							{
								mc.MaterialRegistry->ResetMaterial( i, mc.Mesh->GetMaterialRegistry() );
								modified |= true;
							}
						}

						ImGui::PopID();
						++i;
					}

					Auxiliary::EndTreeNode();
				}

				if( Auxiliary::TreeNode( "Animation" ) )
				{
					ImGui::BeginHorizontal( "##animAssetType" );

					ImGui::Text( "Animation Type" );

					ImGui::SetNextItemWidth( 130.0f );
					
					const std::string previewStr = mc.AnimatorType == AnimatorType::Single ? "Single" : "Animation Controller (AnimGraph)";
					if( ImGui::BeginCombo( "##setanimtype", previewStr.c_str() ) )
					{
						if( ImGui::Selectable( "Single" ) )
						{
							mc.AnimatorType = AnimatorType::Single;
						}

						if( ImGui::Selectable( "Use Animation Controller (AnimGraph)" ) )
						{
							mc.AnimatorType = AnimatorType::AnimationControllerGraph;
						}

						ImGui::EndCombo();
					}

					ImGui::EndHorizontal();
					
					ImGui::BeginHorizontal( "##animAsset" );

					ImGui::Text( "Asset:" );

					ImGui::Spring();

					ImGui::SetNextItemWidth( 130.0f );
					if( mc.AnimationControllerAssetID )
					{
						std::string assetName = std::to_string( mc.AnimationControllerAssetID );
						Auxiliary::InputText( "##assetname", &assetName, ImGuiInputTextFlags_ReadOnly );
					}
					else
						ImGui::InputText( "##assetname", ( char* ) "", 1, ImGuiInputTextFlags_ReadOnly );

					ImGui::Spring();

					if( Auxiliary::ImageButton( EditorIcons::GetIcon( "Inspect" ), ImVec2( 24.0F, 24.0F ) ) )
					{
						m_CurrentFinderType = mc.AnimatorType == AnimatorType::Single ? AssetType::SkeletalAnimation : AssetType::AnimationController;
						open = !open;
					}

					ImGui::EndHorizontal();

					if( mc.AnimatorType == AnimatorType::Single )
					{
						ImGui::BeginHorizontal( "##animLoop" );

						ImGui::Text( "Loop" );

						ImGui::Spring();

						if( ImGui::Checkbox( "##loopanimation", &mc.LoopAnimation ) )
						{
							if( mc.LocalAnimator )
							{
								mc.LocalAnimator->Loop( mc.LoopAnimation );

								if( mc.LoopAnimation && mc.LocalAnimator->IsCompleted() )
									mc.LocalAnimator->PlayFromStart();
							}

							modified = true;
						}

						ImGui::EndHorizontal();
					}

					Auxiliary::EndTreeNode();
				}
			}

			if( Auxiliary::DrawAssetFinder( m_CurrentFinderType, &open, m_CurrentAssetID ) )
			{
				if( m_CurrentFinderType == AssetType::SkeletalMesh )
				{
					mc.Mesh = AssetManager::Get()->GetAssetAs<SkeletalMesh>( m_CurrentAssetID );
					mc.MaterialRegistry = Ref<MaterialRegistry>::Create( mc.Mesh );
				}
				else if( m_CurrentFinderType == AssetType::SkeletalAnimation || m_CurrentFinderType == AssetType::AnimationController ) 
				{
					mc.AnimationControllerAssetID = m_CurrentAssetID;
				}
				else if( m_CurrentFinderType == AssetType::Material )
				{
					// Don't update pure dependencies here because pure dependencies are only for assets and this change is local to this material registry
					mc.MaterialRegistry->SetMaterial( s_CurrentIndex, m_CurrentAssetID );
				}

				modified = true;
			}

			ImGui::PopItemWidth();
			ImGui::NextColumn();

			if( modified ) m_Context->MarkDirty();
		} );

		DrawComponent<CameraComponent>( "Camera", entity, [&]( auto& cc )
		{
			bool modified = false;

			modified =  Auxiliary::DrawBoolControl( "Main Camera", cc.MainCamera );
			modified |= Auxiliary::DrawFloatControl( "Field of View", cc.Fov, 10.0f, 100.0f );

			if( modified ) m_Context->MarkDirty();
		} );

		DrawComponent<PointLightComponent>( "Point Light", entity, [&]( auto& plc )
		{
			bool modified = false;

			modified =  Auxiliary::DrawColorVec3Control( "Light Color", plc.Radiance, 150.0f );
			modified |= Auxiliary::DrawFloatControl( "Light Intensity", plc.Multiplier, 0.0f, 500.0f );
			modified |= Auxiliary::DrawFloatControl( "Radius", plc.Radius, 0.0f, FLT_MAX );
			modified |= Auxiliary::DrawFloatControl( "Falloff", plc.Falloff, 0.0f, 1.0f );

			if( modified ) m_Context->MarkDirty();
		} );

		DrawComponent<DirectionalLightComponent>( "Directional Light", entity, [&]( auto& dlc )
		{
			bool modified = false;

			modified =  Auxiliary::DrawFloatControl( "Intensity", dlc.Intensity, 0.0f, 110.0f );
			modified |= Auxiliary::DrawBoolControl( "Cast shadows", dlc.CastShadows );
			modified |= Auxiliary::DrawColorVec3Control( "Radiance", dlc.Radiance, 1.0f );

			ImGui::PushID( "AtmosphereSky" );

			if( ImGui::CollapsingHeader( "Atmosphere Sky" ) )
			{
				ImGui::Indent();

				auto& rSky = dlc.Sky;

				modified |= Auxiliary::DrawBoolControl( "Enabled", rSky.Enabled );
				modified |= Auxiliary::DrawFloatControl( "Sun illuminance", rSky.SunIlluminance, 0.0f, 500.0f );
				modified |= Auxiliary::DrawFloatControl( "Sky intensity", rSky.Intensity, 0.0f, 20.0f );
				modified |= Auxiliary::DrawFloatControl( "Sun disk size (deg)", rSky.SunDiskSizeDeg, 0.05f, 10.0f );
				modified |= Auxiliary::DrawFloatControl( "Sun disk intensity", rSky.SunDiskIntensity, 0.0f, 10000.0f );
				modified |= Auxiliary::DrawColorVec3Control( "Ground albedo", rSky.GroundAlbedo );
				modified |= Auxiliary::DrawFloatControl( "Horizon fill", rSky.HorizonFill, 0.0f, 1.0f );

				if( ImGui::Button( "Reset to defaults" ) )
				{
					rSky = AtmosphereSkySettings{};
					modified = true;
				}

				ImGui::Unindent();
			}

			ImGui::PopID();

			ImGui::PushID( "VolumetricClouds" );

			if( ImGui::CollapsingHeader( "Volumetric Clouds" ) )
			{
				auto& rClouds = dlc.Clouds;

				ImGui::Indent();

				modified |= Auxiliary::DrawBoolControl( "Enabled", rClouds.Enabled );
				modified |= Auxiliary::DrawBoolControl( "Cast cloud shadows", rClouds.CastShadows );

				if( ImGui::TreeNodeEx( "Layer", ImGuiTreeNodeFlags_DefaultOpen ) )
				{
					modified |= Auxiliary::DrawFloatControl( "Bottom (km)", rClouds.BottomKm, 0.0f, 20.0f );
					modified |= Auxiliary::DrawFloatControl( "Top (km)", rClouds.TopKm, 0.1f, 20.0f );
					ImGui::TreePop();
				}

				if( ImGui::TreeNodeEx( "Shape", ImGuiTreeNodeFlags_DefaultOpen ) )
				{
					modified |= Auxiliary::DrawFloatControl( "Coverage", rClouds.Coverage, 0.0f, 1.0f );
					modified |= Auxiliary::DrawFloatControl( "Density (1/m)", rClouds.Density, 0.0f, 0.5f );
					modified |= Auxiliary::DrawFloatControl( "Cloud type", rClouds.CloudType, 0.0f, 1.0f );
					modified |= Auxiliary::DrawFloatControl( "Erosion", rClouds.Erosion, 0.0f, 1.0f );
					modified |= Auxiliary::DrawFloatControl( "Base noise scale (1/km)", rClouds.BasicNoiseScale, 0.001f, 2.0f );
					modified |= Auxiliary::DrawFloatControl( "Detail noise scale (1/km)", rClouds.DetailNoiseScale, 0.01f, 10.0f );
					modified |= Auxiliary::DrawFloatControl( "Weather scale (1/km)", rClouds.WeatherScale, 0.0005f, 1.0f );
					modified |= Auxiliary::DrawFloatControl( "Curl strength (km)", rClouds.CurlStrength, 0.0f, 5.0f );
					ImGui::TreePop();
				}

				if( ImGui::TreeNodeEx( "Wind" ) )
				{
					modified |= Auxiliary::DrawVec3Control( "Direction", rClouds.WindDirection, 0.01f );
					modified |= Auxiliary::DrawFloatControl( "Speed (km/s)", rClouds.WindSpeed, 0.0f, 1.0f );
					ImGui::TreePop();
				}

				if( ImGui::TreeNodeEx( "Lighting" ) )
				{
					modified |= Auxiliary::DrawFloatControl( "Sun illuminance", rClouds.SunIlluminance, 0.0f, 500.0f );
					modified |= Auxiliary::DrawColorVec3Control( "Sky ambient", rClouds.SkyAmbientColor );
					modified |= Auxiliary::DrawFloatControl( "Ambient scale", rClouds.AmbientScale, 0.0f, 20.0f );
					modified |= Auxiliary::DrawBoolControl( "Ground bounce", rClouds.GroundContribution );
					modified |= Auxiliary::DrawColorVec3Control( "Ground bounce colour", rClouds.GroundBounceColor );
					modified |= Auxiliary::DrawFloatControl( "Phase forward (g)", rClouds.PhaseForward, -0.99f, 0.99f );
					modified |= Auxiliary::DrawFloatControl( "Phase backward (g)", rClouds.PhaseBackward, -0.99f, 0.99f );
					modified |= Auxiliary::DrawFloatControl( "Phase mix", rClouds.PhaseMix, 0.0f, 1.0f );
					modified |= Auxiliary::DrawFloatControl( "Multi scatter extinction", rClouds.MultiScatterExtinction, 0.0f, 1.0f );
					modified |= Auxiliary::DrawFloatControl( "Multi scatter scatter", rClouds.MultiScatterScatter, 0.0f, 1.0f );
					modified |= Auxiliary::DrawFloatControl( "Powder", rClouds.PowderScale, 0.0f, 1.0f );
					ImGui::TreePop();
				}

				if( ImGui::TreeNodeEx( "Shadows" ) )
				{
					modified |= Auxiliary::DrawFloatControl( "Strength", rClouds.ShadowStrength, 0.0f, 4.0f );
					modified |= Auxiliary::DrawFloatControl( "Min light", rClouds.ShadowMinLight, 0.0f, 1.0f );
					ImGui::TreePop();
				}

				if( ImGui::TreeNodeEx( "Quality" ) )
				{
					modified |= Auxiliary::DrawUInt32Control( "March steps", rClouds.MarchSteps, 8u, 256u );
					modified |= Auxiliary::DrawUInt32Control( "Light steps", rClouds.LightSteps, 1u, 16u );
					modified |= Auxiliary::DrawFloatControl( "Light march length (km)", rClouds.LightMarchLengthKm, 0.1f, 10.0f );
					modified |= Auxiliary::DrawFloatControl( "Max march distance (km)", rClouds.MaxTracingDistanceKm, 1.0f, 500.0f );
					modified |= Auxiliary::DrawFloatControl( "Max start distance (km)", rClouds.TracingStartMaxDistanceKm, 1.0f, 500.0f );
					ImGui::TreePop();
				}

				if( ImGui::Button( "Reset to defaults" ) )
				{
					rClouds = VolumetricCloudSettings{};
					modified = true;
				}

				ImGui::Unindent();
			}

			ImGui::PopID();

			if( modified ) m_Context->MarkDirty();
		} );

		DrawComponent<SkylightComponent>( "Skylight", entity, [&]( auto& skl )
		{
			if( Auxiliary::DrawBoolControl( "Dynamic Sky", skl.DynamicSky ) || skl.DynamicSky )
			{
				bool changed = false;

				changed = Auxiliary::DrawFloatControl( "Turbidity", skl.Turbidity );
				changed |= Auxiliary::DrawFloatControl( "Azimuth", skl.Azimuth );
				changed |= Auxiliary::DrawFloatControl( "Inclination", skl.Inclination );

				if( changed ) 
				{
					Application::Get()->DispatchEvent<SkylightEntityModifiedEvent>( glm::vec3{ skl.Turbidity, skl.Azimuth, skl.Inclination } );

					m_Context->MarkDirty();
				}
			}
		} );

		DrawComponent<BoxColliderComponent>( "Box Collider", entity, [&]( BoxColliderComponent& bc )
		{
			bool modified = false;

			{
				Auxiliary::ScopedItemFlag disabledFlag( ImGuiItemFlags_Disabled, bc.AutoAdjustExtent );
				Auxiliary::ScopedStyleVar<float> styleVar( ImGuiStyleVar_Alpha, bc.AutoAdjustExtent ? 0.5f : 1.0f );

				modified = Auxiliary::DrawVec3Control( "Half Extent", bc.HalfExtents, 0.5f );
			}
			
			modified |= Auxiliary::DrawVec3Control( "Offset", bc.Offset, 0.0f );
			modified |= Auxiliary::DrawBoolControl( "Is Trigger", bc.IsTrigger );

			if( Auxiliary::DrawBoolControl( "Auto Adjust Extent", bc.AutoAdjustExtent ) || bc.AutoAdjustExtent )
			{
				auto& transform = entity->GetComponent<TransformComponent>();
				bc.HalfExtents = ( transform.Scale * 0.5f );

				modified |= true;
			}

			if( Auxiliary::DrawPhysicsLayerPicker( "Physics Layer", bc.PhysicsLayerBit ) ) 
			{
				modified |= true;
			}

			if( modified ) m_Context->MarkDirty();
		} );

		DrawComponent<SphereColliderComponent>( "Sphere Collider", entity, [&]( auto& sc )
		{
			bool modified = false;

			modified =  Auxiliary::DrawFloatControl( "Half Radius", sc.Radius );
			modified |= Auxiliary::DrawVec3Control( "Offset", sc.Offset );
			modified |= Auxiliary::DrawBoolControl( "Is Trigger", sc.IsTrigger );

			if( Auxiliary::DrawPhysicsLayerPicker( "Physics Layer", sc.PhysicsLayerBit ) )
			{
				modified |= true;
			}

			if( modified ) m_Context->MarkDirty();
		} );

		DrawComponent<CapsuleColliderComponent>( "Capsule Collider", entity, [&]( auto& cc )
		{
			bool modified = false;

			modified = Auxiliary::DrawFloatControl( "Radius", cc.Radius );
			modified |= Auxiliary::DrawFloatControl( "Half Height", cc.HalfHeight );
			modified |= Auxiliary::DrawVec3Control( "Offset", cc.Offset );
			modified |= Auxiliary::DrawBoolControl( "Is Trigger", cc.IsTrigger );

			if( Auxiliary::DrawPhysicsLayerPicker( "Physics Layer", cc.PhysicsLayerBit ) )
			{
				modified |= true;
			}

			if( modified ) m_Context->MarkDirty();
		} );

		/*
		DrawComponent<MeshColliderComponent>( "Mesh Collider", entity, []( auto& mcc )
		{
			Auxiliary::DrawBoolControl( "Is Trigger", mcc.IsTrigger );
		} );
		*/

		DrawComponent<RigidbodyComponent>( "Rigidbody", entity, [&]( RigidbodyComponent& rb )
		{
			bool modified = false;

			// 1. Body Type
			ImGui::BeginHorizontal( "##setbodytypehz" );
			ImGui::Text( "Body Type" );
			ImGui::Spring();

			const char* pItems[] = { "Static", "Kinematic", "Dynamic" };
			PhysicsRigidBodyType selectedEnum = rb.BodyType;
			const char* pSelected = pItems[ ( int ) selectedEnum ];

			if( ImGui::BeginCombo( "##type", pSelected ) )
			{
				for( unsigned int i = 0u; i < IM_ARRAYSIZE( pItems ); ++i )
				{
					const bool isSelected = ( pSelected == pItems[ i ] );
					if( ImGui::Selectable( pItems[ i ], isSelected ) )
					{
						selectedEnum = ( PhysicsRigidBodyType ) i;
						pSelected = pItems[ i ];

						rb.BodyType = selectedEnum;
					}

					if( isSelected )
					{
						ImGui::SetItemDefaultFocus();
					}
				}

				ImGui::EndCombo();
			}

			ImGui::EndHorizontal();

			ImGui::Separator();

			// 2. Body Settings
			switch( rb.BodyType )
			{
				case PhysicsRigidBodyType::Dynamic:
				case PhysicsRigidBodyType::Kinematic:
				{
					if( m_Context->IsRuntimeRunning() )
					{
						modified |= Auxiliary::DrawFloatControl( "Mass", rb.Mass, 0.0f, FLT_MAX );
						modified |= Auxiliary::DrawFloatControl( "Linear Drag", rb.LinearDrag );
					}
					else
					{
						if( Auxiliary::DrawFloatControl( "Mass", rb.Mass ) )
							rb.Rigidbody->SetMass( rb.Mass );

						if( Auxiliary::DrawFloatControl( "Linear Drag", rb.LinearDrag ) )
							rb.Rigidbody->SetLinearDrag( rb.LinearDrag );
					}
				} break;

				default:
					break;
			}

			//////////////////////////////////////////////////////////////////////////

			ImGui::Columns( 2 );
			ImGui::SetColumnWidth( 0, 125.0f );

			ImGui::BeginHorizontal( "rbMaterial" );
			{
				ImGui::Text( "Physics Material" );

				if( ImGui::BeginItemTooltip() )
				{
					ImGui::Text( "This will override the meshes physics material to an asset of your choice." );
					ImGui::Text( "If there is no mesh then the engine will automatically use the project default physics material. If there is no project default then it will create a internal material for it." );
					ImGui::Text( "You do not need to change this if you wish to keep using the meshes physics material." );

					ImGui::EndTooltip();
				}

				ImGui::NextColumn();

				if( rb.MaterialAssetID != 0 )
				{
					ImGui::InputText( "##physMaterial", ( char* ) std::to_string( rb.MaterialAssetID ).c_str(), 256, ImGuiInputTextFlags_ReadOnly );
				
					if( ImGui::BeginItemTooltip() )
					{
						ImGui::Text( "Overridden." );
						ImGui::EndTooltip();
					}
				}
				else if( entity->HasComponent<StaticMeshComponent>() )
				{
					if( auto& rStaticMesh = entity->GetComponent<StaticMeshComponent>().Mesh; rStaticMesh != nullptr )
					{
						ImGui::InputText( "##physMaterial", ( char* ) std::to_string( rStaticMesh->GetPhysicsMaterial() ).c_str(), 256, ImGuiInputTextFlags_ReadOnly );

						if( ImGui::BeginItemTooltip() )
						{
							ImGui::Text( "Inherited from static mesh." );
							ImGui::EndTooltip();
						}
					}
				}
				else 
				{
					ImGui::InputText( "##physMaterial", ( char* ) "No Asset", 256, ImGuiInputTextFlags_ReadOnly );
				}

				bool openAssetFinder = false;
				if( Auxiliary::ImageButton( EditorIcons::GetIcon( "Inspect" ), ImVec2( 24.0f, 24.0f ) ) )
				{
					openAssetFinder = !openAssetFinder;
					m_CurrentFinderType = AssetType::PhysicsMaterial;

					if( rb.MaterialAssetID != 0 ) 
					{
						m_CurrentAssetID = rb.MaterialAssetID;
					}
				}

				// TODD: Remove double check (condition was already checked when we render the input text)
				if( rb.MaterialAssetID != 0 )
				{
					if( ImGui::Button( "Reset", ImVec2( 24.0f, 24.0f ) ) )
					{
						rb.MaterialAssetID = 0;
						modified = true;
					}
				}

				if( Auxiliary::DrawAssetFinder( m_CurrentFinderType, &openAssetFinder, m_CurrentAssetID ) )
				{
					rb.MaterialAssetID = m_CurrentAssetID;
					modified |= true;
				}
			}
			ImGui::EndHorizontal();

			ImGui::Columns( 1 );

			//////////////////////////////////////////////////////////////////////////

			switch( rb.BodyType )
			{
				case PhysicsRigidBodyType::Dynamic:
				{
					ImGui::PushID( "rbPos" );

					ImGui::Columns( 2 );
					ImGui::SetColumnWidth( 0, 125.0f );

					ImGui::BeginHorizontal( "rbPos" );

					ImGui::Text( "Position Lock" );

					ImGui::NextColumn();

					bool posX = rb.LockFlags & RigidbodyLockFlags::RigidbodyLock_PositionX;
					bool posY = rb.LockFlags & RigidbodyLockFlags::RigidbodyLock_PositionY;
					bool posZ = rb.LockFlags & RigidbodyLockFlags::RigidbodyLock_PositionZ;

					ImGui::PushMultiItemsWidths( 3, ImGui::CalcItemWidth() );
					ImGui::PushStyleVar( ImGuiStyleVar_ItemSpacing, ImVec2{ 1.0f, 0.0f } );

					if( ImGui::Checkbox( "##posX", &posX ) )
					{
						if( posX )
							rb.LockFlags |= RigidbodyLockFlags::RigidbodyLock_PositionX;
						else
							rb.LockFlags &= ~RigidbodyLockFlags::RigidbodyLock_PositionX;

						modified |= true;
					}

					ImGui::PopItemWidth();

					if( ImGui::Checkbox( "##posY", &posY ) )
					{
						if( posY )
							rb.LockFlags |= RigidbodyLockFlags::RigidbodyLock_PositionY;
						else
							rb.LockFlags &= ~RigidbodyLockFlags::RigidbodyLock_PositionY;

						modified |= true;
					}

					ImGui::PopItemWidth();

					if( ImGui::Checkbox( "##posZ", &posZ ) )
					{
						if( posZ )
							rb.LockFlags |= RigidbodyLockFlags::RigidbodyLock_PositionZ;
						else
							rb.LockFlags &= ~RigidbodyLockFlags::RigidbodyLock_PositionZ;

						modified |= true;
					}

					ImGui::PopItemWidth();

					ImGui::PopStyleVar();

					ImGui::EndHorizontal();

					ImGui::Columns( 1 );

					ImGui::PopID();

					//////////////////////////////////////////////////////////////////////////

					ImGui::PushID( "rbRot" );

					ImGui::Columns( 2 );
					ImGui::SetColumnWidth( 0, 125.0f );

					ImGui::BeginHorizontal( "rbRot" );

					ImGui::Text( "Rotation Lock" );

					ImGui::NextColumn();

					ImGui::PushMultiItemsWidths( 3, ImGui::CalcItemWidth() );
					ImGui::PushStyleVar( ImGuiStyleVar_ItemSpacing, ImVec2{ 1.0f, 0 } );

					bool rotX = rb.LockFlags & RigidbodyLockFlags::RigidbodyLock_RotationX;
					bool rotY = rb.LockFlags & RigidbodyLockFlags::RigidbodyLock_RotationY;
					bool rotZ = rb.LockFlags & RigidbodyLockFlags::RigidbodyLock_RotationZ;

					if( ImGui::Checkbox( "##rotX", &rotX ) )
					{
						if( rotX )
							rb.LockFlags |= RigidbodyLockFlags::RigidbodyLock_RotationX;
						else
							rb.LockFlags &= ~RigidbodyLockFlags::RigidbodyLock_RotationX;

						modified |= true;
					}

					ImGui::PopItemWidth();

					if( ImGui::Checkbox( "##rotY", &rotY ) )
					{
						if( rotY )
							rb.LockFlags |= RigidbodyLockFlags::RigidbodyLock_RotationY;
						else
							rb.LockFlags &= ~RigidbodyLockFlags::RigidbodyLock_RotationY;

						modified |= true;
					}

					ImGui::PopItemWidth();

					if( ImGui::Checkbox( "##rotZ", &rotZ ) )
					{
						if( rotZ )
							rb.LockFlags |= RigidbodyLockFlags::RigidbodyLock_RotationZ;
						else
							rb.LockFlags &= ~RigidbodyLockFlags::RigidbodyLock_RotationZ;

						modified |= true;
					}

					ImGui::PopStyleVar();

					ImGui::EndHorizontal();

					ImGui::Columns( 1 );

					ImGui::PopID();
				} break;

				default:
					break;
			}

			if( modified ) m_Context->MarkDirty();
		} );

		DrawComponent<CharacterMovementComponent>( "Character Movement", entity, [ & ]( CharacterMovementComponent& cm )
		{
			bool modified = false;
			modified =  Auxiliary::DrawFloatControl( "Step Offset", cm.StepOffset );
			modified |= Auxiliary::DrawBoolControl( "No Gravity", cm.NoGravity );
			modified |= Auxiliary::DrawBoolControl( "Control Movement In Air", cm.ControlMovementInAir );
			modified |= Auxiliary::DrawBoolControl( "Control Rotation In Air ", cm.ControlRotationInAir );

			ImGui::Columns( 2 );
			ImGui::SetColumnWidth( 0, 125.0f );

			bool openAssetFinder = false;
			ImGui::BeginHorizontal( "cmPhysMaterial" );
			{
				ImGui::Text( "Physics Material" );
				ImGui::NextColumn();

				ImGui::InputText( "##physMaterial", ( char* ) std::to_string( cm.PhysicsMaterialAssetID ).c_str(), 256, ImGuiInputTextFlags_ReadOnly );

				if( Auxiliary::ImageButton( EditorIcons::GetIcon( "Inspect" ), ImVec2( 24, 24 ) ) )
				{
					m_CurrentFinderType = AssetType::PhysicsMaterial;
					openAssetFinder = true;

					if( cm.PhysicsMaterialAssetID != 0 )
						m_CurrentAssetID = cm.PhysicsMaterialAssetID;
				}

				{
					Auxiliary::ScopedDisabledFlag( cm.PhysicsMaterialAssetID == 0 );
					
					// TODO: What about prefabs?
					// we should reset it to the prefab value
					// and not zero.
					if( ImGui::Button( "Reset" ) )
					{
						m_CurrentAssetID = cm.PhysicsMaterialAssetID = 0llu;
					}
				}
			}
			ImGui::EndHorizontal();

			if( Auxiliary::DrawAssetFinder( m_CurrentFinderType, &openAssetFinder, m_CurrentAssetID ) )
			{
				cm.PhysicsMaterialAssetID = m_CurrentAssetID;
				modified |= true;
			}

			if( modified ) m_Context->MarkDirty();
		} );

		DrawComponent<BillboardComponent>( "Billboard", entity, [&](auto& bc) 
		{
			bool open = false;

			if( Auxiliary::ImageButton( EditorIcons::GetIcon( "Inspect" ), ImVec2( 24, 24 ) ) )
			{
				m_CurrentFinderType = AssetType::Texture;
				open = true;

				if( bc.AssetID != 0 )
					m_CurrentAssetID = bc.AssetID;
			}

			ImGui::SameLine();

			if( Auxiliary::DrawAssetFinder( m_CurrentFinderType, &open, m_CurrentAssetID ) )
			{
				bc.AssetID = m_CurrentAssetID;
				
				m_Context->MarkDirty();
			}
		} );

		DrawComponent<AudioPlayerComponent>( "Audio Player", entity, [&]( AudioPlayerComponent& ap )
		{
			bool modified = false;

			{
				bool open = false;			
				
				// Push disabled flag if runtime running
				Auxiliary::ScopedDisabledFlag disabledFlag( m_IsReadOnly );

				if( Auxiliary::ImageButton( EditorIcons::GetIcon( "Inspect" ), ImVec2( 24, 24 ) ) )
				{
					m_CurrentFinderType = AssetType::Sound;
					open = true;

					if( ap.SpecAssetID != 0 )
						m_CurrentAssetID = ap.SpecAssetID;
				}

				ImGui::SameLine();

				if( Auxiliary::DrawAssetFinder( { AssetType::GraphSound, AssetType::Sound }, &open, m_CurrentAssetID ) )
				{
					ap.SpecAssetID = m_CurrentAssetID;
					modified = true;
				}

				ImGui::PushID( ( int ) ap.UniqueID );

				if( ap.SpecAssetID != 0 )
					ImGui::InputText( "##2dplayerid", ( char* ) std::to_string( ap.SpecAssetID ).c_str(), 256, ImGuiInputTextFlags_ReadOnly );
				else
					ImGui::InputText( "##2dplayerid", ( char* ) "", 256, ImGuiInputTextFlags_ReadOnly );

				ImGui::PopID();
			}

			if( m_IsReadOnly )
			{
				Ref<SoundBase> sound = AudioSystem::Get().FindSound( ap.UniqueID );
				if( sound )
				{
					if( Auxiliary::DrawBoolControl( "Loop", ap.Loop ) ) 
						sound->Loop( ap.Loop );

					if( Auxiliary::DrawBoolControl( "Mute", ap.Mute ) ) 
						sound->SetVolume( ap.Mute ? 0.0f : ap.Volume );
					
					if( Auxiliary::DrawBoolControl( "Spatialisation", ap.Spatialisation ) )
						sound->SetSpatialisation( ap.Spatialisation );

					if( Auxiliary::DrawFloatControl( "Volume", ap.Volume, 0.0f, 100.0f ) )
						sound->SetVolume( ap.Volume );

					if( Auxiliary::DrawFloatControl( "Pitch", ap.Pitch, 0.0f, 100.0f ) )
						sound->SetPitch( ap.Pitch );
				}
				else
				{
					ImGui::Text( "Sound could not be found in active scene. This should not happen and may indicate a bug in the application." );

					ImGui::Text( "Looking for: %" PRIu64 "(ASSET/%" PRIu64 "). Was it marked for destruction?", 
						( uint64_t ) ap.UniqueID, 
						( uint64_t ) ap.SpecAssetID );
				}
			}
			else
			{
				modified |= Auxiliary::DrawBoolControl( "Loop", ap.Loop );
				modified |= Auxiliary::DrawBoolControl( "Mute", ap.Mute );
				modified |= Auxiliary::DrawBoolControl( "Spatialization", ap.Spatialisation );

				modified |= Auxiliary::DrawFloatControl( "Volume", ap.Volume, 0.0f, 100.0f );
				modified |= Auxiliary::DrawFloatControl( "Pitch", ap.Pitch, 0.0f, 100.0f );

#if SAT_FEATURE_SOUNDGROUPS
				ImGui::PushID( "##select_sound_grp" );

				if( Auxiliary::ImageButton( EditorIcons::GetIcon( "Inspect" ), ImVec2( 24, 24 ) ) )
				{
					open = true;
				}

				ImGui::PopID();

				if( open == true && !ImGui::IsPopupOpen( "SoundGroupPopup" ) )
				{
					ImGui::OpenPopup( "SoundGroupPopup" );
					open = false;
				}

				ImGui::SetNextWindowSize( { 250.0f, 0.0f } );
				if( ImGui::BeginPopup( "SoundGroupPopup", ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize ) )
				{
					bool PopupModified = false;

					if( ImGui::BeginListBox( "##ASSETLIST", ImVec2( -FLT_MIN, 0.0f ) ) )
					{
						for( const auto& rSoundGroup : Project::GetActiveProject()->GetSoundGroups() )
						{
							ImGui::PushID( rSoundGroup->GetName().c_str() );

							if( ImGui::Selectable( rSoundGroup->GetName().c_str(), false ) )
							{
								ap.SoundGroup = rSoundGroup;

								PopupModified = true;
							}

							ImGui::PopID();

							//if( Selected )
							//	ImGui::SetItemDefaultFocus();
						}

						ImGui::EndListBox();
					}

					if( PopupModified )
					{
						ImGui::CloseCurrentPopup();

						modified |= true;
						open = false;
					}

					ImGui::EndPopup();
				}
#endif
			}

			if( modified ) m_Context->MarkDirty();
		} );

		DrawComponent<AudioListenerComponent>( "Audio Listener", entity, [ & ]( auto& al )
		{
			bool modified = false;

			modified = Auxiliary::DrawBoolControl( "Primary", al.Primary );
			modified |= Auxiliary::DrawVec3Control( "Direction", al.Direction );
			modified |= Auxiliary::DrawFloatControl( "ConeInnerAngle", al.ConeInnerAngle );
			modified |= Auxiliary::DrawFloatControl( "ConeOuterAngle", al.ConeOuterAngle );

			if( modified ) m_Context->MarkDirty();
		} );

		DrawComponent<NavigationMeshSpecificationComponent>( "Navigation Specification", entity, [ & ]( auto& nms )
		{
			SharedPtr<NavBoundsEntity> boundsEntity = entity.As<NavBoundsEntity>();

			Auxiliary::DisabledFlag disabledFlag( true );
			Auxiliary::DrawVec3Control( "Extent", nms.Extent );
			disabledFlag.Pop();

			{
				auto& transform = entity->GetComponent<TransformComponent>();
				nms.Extent = transform.Scale;
			}

			if( ImGui::Button( "Build" ) )
			{
				nms.HasBuilt = true;

				if( boundsEntity )
				{
					boundsEntity->GatherGeometryAndBuild();
				}
			}

			if( boundsEntity->NeedsRebuilding() )
			{
				Auxiliary::DrawRedWarningBox( "A rebuild is required for the changes to have effect!" );
			}
		} );

		DrawComponent<BehaviourTreeComponent>( "Behaviour Tree", entity, [ & ]( auto& btc ) 
		{
			bool modified = false;

			{
				bool open = false;

				// Push disabled flag if runtime running
				Auxiliary::ScopedDisabledFlag disabledFlag( m_IsReadOnly );

				if( Auxiliary::ImageButton( EditorIcons::GetIcon( "Inspect" ), ImVec2( 24.0f, 24.0f ) ) )
				{
					m_CurrentFinderType = AssetType::BehaviourTree;
					open = true;

					if( btc.BehaviourTreeAssetID != 0 )
						m_CurrentAssetID = btc.BehaviourTreeAssetID;
				}

				ImGui::SameLine();

				if( Auxiliary::DrawAssetFinder( m_CurrentFinderType, &open, m_CurrentAssetID ) )
				{
					btc.BehaviourTreeAssetID = m_CurrentAssetID;
					modified = true;
				}

				ImGui::PushID( ( void* ) &btc );

				if( btc.BehaviourTreeAssetID != 0 )
					ImGui::InputText( "##btcAstID", ( char* ) std::to_string( btc.BehaviourTreeAssetID ).c_str(), 256, ImGuiInputTextFlags_ReadOnly );
				else
					ImGui::InputText( "##btcAstID", ( char* ) "", 256, ImGuiInputTextFlags_ReadOnly );

				ImGui::PopID();
			}

			if( modified ) m_Context->MarkDirty();
		} );

		DrawComponent<TextComponent>( "Text", entity, [ & ]( TextComponent& rTextComp ) 
		{
			bool modified = false;

			ImGui::Text( "Text" );
			ImGui::SameLine();
			if( Auxiliary::InputText( "##textinput", &rTextComp.Text ) )
				modified = true;

			if( Auxiliary::DrawColorVec4Control( "Color", rTextComp.Color ) )
				modified = true;
		
			{
				bool open = false;

				Auxiliary::ScopedDisabledFlag disabledIfRT( m_IsReadOnly );

				ImGui::TextDisabled( "%" PRIu64, ( uint64_t ) rTextComp.FontAssetID.AssetID );

				ImGui::SameLine();

				if( Auxiliary::ImageButton( EditorIcons::GetIcon( "Inspect" ), ImVec2( 24.0F, 24.0F ) ) )
				{
					m_CurrentFinderType = AssetType::Font;
					open = true;

					if( rTextComp.FontAssetID != 0 )
						m_CurrentAssetID = rTextComp.FontAssetID;
				}

				ImGui::SameLine();

				if( Auxiliary::DrawAssetFinder( m_CurrentFinderType, &open, m_CurrentAssetID ) )
				{
					rTextComp.FontAssetID = m_CurrentAssetID;
					modified = true;
				}
			}
		} );

		DrawComponent<CameraShakeComponent>( "Camera Shake", entity, [ & ]( CameraShakeComponent& csc )
		{
			bool modified = false;

			{
				bool open = false;

				// We do push any disabled flags here because it's safe to
				// edit this during runtime.
				//Auxiliary::ScopedDisabledFlag disabledFlag( m_IsReadOnly );

				ImGui::Text( "Camera Shake Asset" );

				ImGui::SameLine();

				if( Auxiliary::ImageButton( EditorIcons::GetIcon( "Inspect" ), ImVec2( 24.0f, 24.0f ) ) )
				{
					m_CurrentFinderType = AssetType::CameraShakeDescriptor;
					open = true;

					if( csc.CameraShakeDescriptorID != 0 )
						m_CurrentAssetID = csc.CameraShakeDescriptorID;
				}

				ImGui::SameLine();

				if( Auxiliary::DrawAssetFinder( m_CurrentFinderType, &open, m_CurrentAssetID ) )
				{
					csc.CameraShakeDescriptorID = m_CurrentAssetID;
					modified = true;
				}

				ImGui::PushID( ( void* ) &csc );

				if( csc.CameraShakeDescriptorID != 0 )
					ImGui::InputText( "##cscAstID", ( char* ) std::to_string( csc.CameraShakeDescriptorID ).c_str(), 256, ImGuiInputTextFlags_ReadOnly );
				else
					ImGui::InputText( "##cscAstID", ( char* ) "", 256, ImGuiInputTextFlags_ReadOnly );

				ImGui::PopID();
			}

			if( modified ) m_Context->MarkDirty();
		} );
	}

	template<typename T, typename UIFunction>
	void Saturn::SceneHierarchyPanel::DrawComponent( const std::string& name, SharedPtr<Entity> entity, UIFunction uiFunction )
	{
		// TODO: Support multiple selections (for this function)
		if( entity->HasComponent<T>() )
		{
			bool removeComponent = false;
			bool removeComponentSelection = false;

			auto& component = entity->GetComponent<T>();

			const bool open = ImGui::TreeNodeEx( ( void* ) ( ( uintptr_t ) entity.Get() | typeid( T ).hash_code() ), ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_AllowItemOverlap, name.c_str() );

			ImGui::SameLine();
			ImGui::PushStyleColor( ImGuiCol_Button, ImVec4( 0, 0, 0, 0 ) );
			ImGui::PushStyleColor( ImGuiCol_ButtonActive, ImVec4( 0, 0, 0, 0 ) );
			if( ImGui::Button( "+" ) )
			{
				ImGui::OpenPopup( "ComponentSettings" );
			}

			ImGui::PopStyleColor( 2 );

			if( ImGui::BeginPopup( "ComponentSettings" ) )
			{
				Auxiliary::DisabledFlag disabledIfReadOnly( m_IsReadOnly );

				// TODO: Add compile time flags to this
				if constexpr( 
					!std::is_same<T, TransformComponent>() && 
					!std::is_same<T, NavigationMeshSpecificationComponent>() && 
					!std::is_same<T, PrefabComponent>() )
				{
					if( ImGui::MenuItem( "Remove component" ) )
						removeComponent = true;

					if( ImGui::MenuItem( "Remove component from selection" ) )
						removeComponentSelection = true;

					ImGui::Separator();
				}

				if( ImGui::MenuItem( "Reset component" ) )
				{
					entity->RemoveComponent<T>();
					entity->AddComponent<T>();
				}

				if( ImGui::MenuItem( "Paste component" ) )
				{
					if( m_CopyComponentData.Buffer.Size > 0 && m_CopyComponentData.Hash == entt::type_id<T>().hash() )
					{
						component = m_CopyComponentData.Buffer.Read<T>( 0 );
					}
				}

				disabledIfReadOnly.Pop();

				if( ImGui::MenuItem( "Copy component" ) )
				{
					if( m_CopyComponentData.Buffer.Size > 0 )
						m_CopyComponentData.Buffer.Free();

					m_CopyComponentData.Hash = entt::type_id<T>().hash();

					m_CopyComponentData.Buffer.Allocate( sizeof( T ) );
					m_CopyComponentData.Buffer.Write( reinterpret_cast< void* >( &component ), sizeof( T ), 0 );
				}

				ImGui::EndPopup();
			}

			if( open )
			{
				uiFunction( component );
				ImGui::NextColumn();
				ImGui::Columns( 1 );
				ImGui::TreePop();
			}
			ImGui::Separator();

			if( removeComponent )
			{
				entity->RemoveComponent<T>();
			}

			if( removeComponentSelection )
			{
				auto selection = EntitySelectionManager::Get()->GetSelectionContexts( m_Context.Get() );
				for( auto& rEntity : selection )
				{
					rEntity->RemoveComponent<T>();
				}
			}
		}
	}

}

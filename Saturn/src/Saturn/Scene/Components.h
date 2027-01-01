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

#include "Saturn/Core/Maths.h"
#include "Saturn/Core/UUID.h"
#include "Saturn/Core/Renderer/SceneCamera.h"

#include "Saturn/Asset/MemoryAssetDependency.h"

#include "Saturn/Vulkan/EnvironmentMap.h"
#include "Saturn/Vulkan/Mesh.h"

#include "Saturn/Physics/PhysicsBodyType.h"

#include "Saturn/GameFramework/CameraShake/CameraShakeInstance.h"

// TODO: Should not be included...
#include "Saturn/Animation/Animator.h"

#include <string>

#include <glm/glm.hpp>
#include <glm/gtx/quaternion.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace Saturn {

	struct TransformComponent
	{
	private:
		friend class SceneSerialiser;
	private:
		// NOTE: Quaternions in GLM are WXYZ!
		// It would be better to have them as XYZW, however, this causes many issues
		// such as issues with physics even though PhysX uses XYZW and other issues with transform decomposition.
		glm::quat  RotationQuat ={ 1.0f, 0.0f, 0.0f, 0.0f };
		glm::vec3  Rotation = { 0.0f, 0.0f, 0.0f };
	public:
		glm::vec3  Position ={ 0.0f , 0.0f, 0.0f };
		glm::vec3  Scale	={ 1.0f , 1.0f, 1.0f };

		static constexpr glm::vec3 Up ={ 0.0f, 1.0f, 0.0f };
		static constexpr glm::vec3 Right ={ 1.0f, 0.0f, 0.0f };
		static constexpr glm::vec3 Forward ={ 0.0f, 0.0f, -1.0f };

		TransformComponent( void ) = default;
		TransformComponent( const TransformComponent& ) = default;
		TransformComponent( const glm::vec3& rPosition )
			: Position( rPosition )
		{
		}

		glm::mat4 GetTransform() const
		{
			return glm::translate( glm::mat4( 1.0f ), Position )
				* glm::toMat4( RotationQuat )
				* glm::scale( glm::mat4( 1.0f ), Scale );
		}
		
		void SetTransform( const glm::mat4& rTransfrom )
		{
			Maths::DecomposeTransform( rTransfrom, Position, RotationQuat, Scale );
			Rotation = glm::eulerAngles( RotationQuat );
		}

		// NOTE: Rotation should be specified in euler angles.
		void SetPositionRotationScale( const glm::vec3& rPosition, const glm::vec3& rRotation, const glm::vec3& rScale )
		{
			Position = rPosition;
			SetRotation( rRotation );
			Scale = rScale;
		}

		// NOTE: Rotation should be specified in quaternion form.
		void SetPositionRotationScale( const glm::vec3& rPosition, const glm::quat& rRotation, const glm::vec3& rScale )
		{
			Position = rPosition;
			SetRotation( rRotation );
			Scale = rScale;
		}

		// Where rotation is a euler angle.
		// Rotational values must be radians.
		void SetRotation( const glm::vec3& rotation ) 
		{
			Rotation = rotation;
			RotationQuat = glm::quat( rotation );
		}

		void SetRotationInDeg( const glm::vec3& rotation )
		{
			Rotation = glm::radians( rotation );
			RotationQuat = glm::quat( Rotation );
		}

		// Rotational values must be radians.
		void SetRotation( const glm::quat& rotation )
		{
			RotationQuat = rotation;
			Rotation = glm::eulerAngles( rotation );
		}

		// Rotational values will be in radians.
		glm::quat GetRotation() const
		{
			return RotationQuat;
		}

		// Rotational values will be in radians.
		glm::vec3 GetRotationEuler() const
		{
			return Rotation;
		}
	};

	struct TagComponent
	{
		std::string Tag;

		TagComponent() = default;
		TagComponent( const TagComponent& ) = default;
		TagComponent( const std::string& tag ) : Tag( tag ) {}
	};

	struct IdComponent
	{
		UUID ID;

		IdComponent() = default;
		IdComponent( const IdComponent& ) = default;
		IdComponent( const UUID& uuid ) : ID( uuid ) {}
	};

	struct StaticMeshComponent
	{
		MemoryAssetDependency<AssetType::StaticMesh> AssetID;

		// TODO: Change to Asset ID
		Ref<Saturn::StaticMesh> Mesh;
		// We always want to store our own material registry because there will be one in the asset however that is global for all of the same meshes in the scene and what if we want to just locally change one asset.
		Ref<Saturn::MaterialRegistry> MaterialRegistry;

		StaticMeshComponent() = default;
		StaticMeshComponent( const StaticMeshComponent& rOther ) 
			: AssetID( rOther.AssetID ), Mesh( rOther.Mesh )
		{
			MaterialRegistry = Ref<Saturn::MaterialRegistry>::Create();
			MaterialRegistry->Copy( rOther.MaterialRegistry );
		}

		StaticMeshComponent( Ref<Saturn::StaticMesh>& rMesh )
			: Mesh( rMesh ) {}

		operator Ref<Saturn::StaticMesh>() { return Mesh; }
	};

	struct SkeletalMeshComponent
	{
		MemoryAssetDependency<AssetType::SkeletalMesh> AssetID;

		// TODO: Change to Asset ID
		Ref<Saturn::SkeletalMesh> Mesh;
		// We always want to store our own material registry because there will be one in the asset however that is global for all of the same meshes in the scene and what if we want to just locally change one asset.
		Ref<Saturn::MaterialRegistry> MaterialRegistry;
		
		// Animation
		MemoryAssetDependency<AssetType::AnimationController> AnimationControllerAssetID;

		// LocalAnimator is only valid for runtime objects
		Ref<Animator> LocalAnimator;

		AnimatorType AnimatorType = AnimatorType::Single;

		// Only used when for single animators.
		bool LoopAnimation = false;

		SkeletalMeshComponent() = default;

		SkeletalMeshComponent( const SkeletalMeshComponent& rOther ) 
			: AssetID( rOther.AssetID ), Mesh( rOther.Mesh ), AnimationControllerAssetID( rOther.AnimationControllerAssetID ),
			  AnimatorType( rOther.AnimatorType ), LoopAnimation( rOther.LocalAnimator )
		{
			// NB: I'm not gonna copy LocalAnimator here 
			// because really it should never be set here.
			// As this ctor is only called from a copy.
			MaterialRegistry = Ref<Saturn::MaterialRegistry>::Create();
			MaterialRegistry->Copy( rOther.MaterialRegistry );
		}

		SkeletalMeshComponent( Ref<Saturn::SkeletalMesh>& rMesh )
			: Mesh( rMesh ) 
		{
		}

		operator Ref<Saturn::SkeletalMesh>() { return Mesh; }
	};
	
	struct VolumetricCloudSettings
	{
		bool Enabled = false;
		bool CastShadows = true;

		float BottomKm = 1.5f;
		float TopKm = 4.5f;

		// Shape
		float Coverage = 0.6f;
		
		float Density = 0.02f;
		
		// 0 = weather map type, 1 = all cumulus
		float CloudType = 0.5f;
		
		// Detail erosion strength
		float Erosion = 0.3f;
		
		// 1/km
		float BasicNoiseScale = 0.12f;
		
		// 1/km
		float DetailNoiseScale = 0.6f;
		
		// 1/km
		float WeatherScale = 0.016f;        
		// km
		float CurlStrength = 0.3f;

		// Wind
		glm::vec3 WindDirection = { 0.866f, 0.0f, 0.5f };
		// Speed (km/s)
		float WindSpeed = 0.02f;

		// Lighting
		float SunIlluminance = 10.0f;
		glm::vec3 SkyAmbientColor = { 0.45f, 0.55f, 0.75f };
		float AmbientScale = 1.0f;
		glm::vec3 GroundBounceColor = { 0.20f, 0.18f, 0.15f };
		bool GroundContribution = true;
		float PhaseForward = 0.8f;
		float PhaseBackward = -0.3f;
		float PhaseMix = 0.3f;
		float MultiScatterExtinction = 0.5f;
		float MultiScatterScatter = 0.5f;
		float PowderScale = 1.0f;

		// Quality
		uint32_t MarchSteps = 64u;
		uint32_t LightSteps = 6u;
		float LightMarchLengthKm = 2.0f;
		float MaxTracingDistanceKm = 60.0f;
		float TracingStartMaxDistanceKm = 60.0f;

		// Shadows
		float ShadowStrength = 0.25f;
		float ShadowMinLight = 0.2f;
	};

	struct AtmosphereSkySettings
	{
		bool Enabled = true;

		float SunIlluminance = 10.0f;
		float Intensity = 1.0f;
		float SunDiskSizeDeg = 0.8f;
		float SunDiskIntensity = 100.0f;

		glm::vec3 GroundAlbedo = { 0.3f, 0.3f, 0.3f };

		// 0 = velow the horizon so physical ground is very dark around sunrise or sunset,
		// 1 = continue the horizon colour downwards, darkening towards straight down.
		float HorizonFill = 1.0f;
	};

	struct DirectionalLightComponent
	{
		glm::vec3 Radiance = { 1.0f, 1.0f, 1.0f };

		float Intensity = 1.0f;
		bool CastShadows = true;

		VolumetricCloudSettings Clouds;
		AtmosphereSkySettings Sky;
	};

	struct CameraComponent
	{
		Ref<SceneCamera> Camera;
		bool MainCamera = false;
		float Fov = 45.0f;

		CameraComponent() 
		{
			Camera = Ref<SceneCamera>::Create( Fov, 1280.0f, 720.0f );
		}
	};

	// Preetham sky
	struct SkylightComponent 
	{
		EnvironmentMap Map;

		bool DynamicSky = true;

		float Turbidity = 2.0f;
		float Azimuth = 0.0f;
		float Inclination = 0.0f;

		SkylightComponent() = default;
		SkylightComponent( const SkylightComponent& other ) = default;
	};

	struct BoxColliderComponent
	{
		glm::vec3 HalfExtents = { 0.5f, 0.5f, 0.5f };
		glm::vec3 Offset = { 0.0f, 0.0f, 0.0f };

		bool IsTrigger = false;
		bool AutoAdjustExtent = false;

		// We only store the internal
		// number and not the whole physics layer.
		//
		// What this means that is if we have a new layer
		// called Transparent and it's layer bit is 2
		// the value of PhysicsLayer will equal 2.
		//
		// TLDR: PhysicsLayerBit is the bit index
		//		 of the layer mask, (0-31).
		//
		u16 PhysicsLayerBit = 0;

		BoxColliderComponent() = default;
		BoxColliderComponent( const glm::vec3& extents ) : HalfExtents( extents ) { }
	};

	struct SphereColliderComponent
	{
		glm::vec3 Offset = { 0.0f, 0.0f, 0.0f };
		float Radius = 1.0f;

		// We only store the internal
		// number and not the whole physics layer.
		//
		// What this means that is if we have a new layer
		// called Transparent and it's layer bit is 2
		// the value of PhysicsLayer will equal 2.
		//
		// TLDR: PhysicsLayerBit is the bit index
		//		 of the layer mask, (0-31).
		//
		u16 PhysicsLayerBit = 0;

		bool IsTrigger = false;

		SphereColliderComponent() = default;
		SphereColliderComponent( float radius ) : Radius( radius ) { }
	};

	struct CapsuleColliderComponent
	{
		glm::vec3 Offset = { 0.0f, 0.0f, 0.0f };

		float Radius = 1.0f;
		float HalfHeight = 1.0f;

		// We only store the internal
		// number and not the whole physics layer.
		//
		// What this means that is if we have a new layer
		// called Transparent and it's layer bit is 2
		// the value of PhysicsLayer will equal 2.
		//
		// TLDR: PhysicsLayerBit is the bit index
		//		 of the layer mask, (0-31).
		//
		u16 PhysicsLayerBit = 0;

		bool IsTrigger = false;

		CapsuleColliderComponent() = default;
		CapsuleColliderComponent( float radius, float height ) : Radius( radius ), HalfHeight( height ) { }
	};

	class PhysicsCharacterController;
	struct CharacterMovementComponent
	{
		PhysicsCharacterController* CharacterMovement = nullptr;

		float StepOffset = 0.3f;

		// We only store the internal
		// number and not the whole physics layer.
		//
		// What this means that is if we have a new layer
		// called Transparent and it's layer bit is 2
		// the value of PhysicsLayer will equal 2.
		//
		// TLDR: PhysicsLayerBit is the bit index
		//		 of the layer mask, (0-31).
		//
		u16 PhysicsLayerBit = 0;

		bool NoGravity = false;
		bool ControlMovementInAir = false;
		bool ControlRotationInAir = false;

		MemoryAssetDependency<AssetType::PhysicsMaterial> PhysicsMaterialAssetID;

		CharacterMovementComponent() = default;
		CharacterMovementComponent( float stepOffset, bool noGravity, bool controlMovementInAir, bool controlRotationInAir ) : StepOffset( stepOffset ), NoGravity( noGravity ), ControlMovementInAir( controlMovementInAir ), ControlRotationInAir( controlRotationInAir ) {}
	};

	// TODO: Do we really want to store the rigid body here?
	class PhysicsRigidBody;
	struct RigidbodyComponent
	{
		PhysicsRigidBody* Rigidbody = nullptr;

		float Mass = 2.0f;
		float LinearDrag = 1.0f;

		PhysicsRigidBodyType BodyType = PhysicsRigidBodyType::Dynamic;
		uint8_t LockFlags = 0;

		MemoryAssetDependency<AssetType::PhysicsMaterial> MaterialAssetID;

		RigidbodyComponent() = default;
		RigidbodyComponent( bool ccd, float mass, float linearDrag, uint8_t lockFlags )
			: Mass( mass ), LinearDrag( linearDrag ), LockFlags( lockFlags )
		{
		}
	};

	struct PointLightComponent
	{
		glm::vec3 Radiance = { 1.0f, 1.0f, 1.0f };
		float Intensity = 1.0f;
		float Multiplier = 1.0f;
		float LightSize = 0.5f;
		float Radius = 10.0f;
		float MinRadius = 1.f;
		float Falloff = 1.f;
	};

	struct RelationshipComponent
	{
		UUID Parent = 0;

		std::vector<UUID> ChildrenID;

		RelationshipComponent() = default;
		RelationshipComponent( const RelationshipComponent& other ) = default;
		RelationshipComponent( UUID parent ) : Parent( parent ) {}
	};

	enum PrefabUpdateFlags : uint8_t
	{
		// Default flags, adds new components, updates the overrides flags and removes 
		// any removed components.
		PrefabUpdateFlag_NoFlags = 0,
		
		// When a component is removed in our local instance, do not respect the change done in the master
		// prefab and keep the component removed.
		PrefabUpdateFlag_DoNotAddRemovedComponents = BIT( 0 ),

		// When a component is added in the master instance, we do not respect that change
		// and keep the component out of our instance.
		PrefabUpdateFlag_DoNotAddAddedComponents   = BIT( 1 ),

		// Do not respect any updates from the master instance.
		PrefabUpdateFlag_IgnoreEverything		   = BIT( 2 ),
	};

	struct PrefabComponent
	{
		MemoryAssetDependency<AssetType::Prefab> AssetID;

		// The ID of the OG entity that is held in the prefab asset,
		// because when a prefab is created a new ID is generated.
		UUID EntityIDInPrefab = 0;

		bool Modified = false;

		uint8_t Flags = PrefabUpdateFlag_NoFlags;

		PrefabComponent() = default;
		PrefabComponent( PrefabComponent& other ) = default;
		PrefabComponent( Saturn::AssetID id ) : AssetID( id ) {}
	};

	class SoundGroup;
	struct AudioPlayerComponent
	{
		MemoryAssetDependency<AssetType::Sound, AssetType::GraphSound> SpecAssetID;
		UUID UniqueID;
		bool Loop = false;
		bool Mute = false;
		bool Spatialisation = false;
		float Volume = 1.0f;
		float Pitch = 1.0f;
		Ref<SoundGroup> SoundGroup;
	};

	struct AudioListenerComponent
	{
		bool Primary = false;
		glm::vec3 Direction = TransformComponent::Forward;

		// Radians not degrees
		float ConeInnerAngle = 0.0f;
		float ConeOuterAngle = 0.0f;
	};

	// NOTE: This component only exists in the Editor.
	struct BillboardComponent
	{
		MemoryAssetDependency<AssetType::Texture> AssetID;

		BillboardComponent() = default;
		BillboardComponent( const BillboardComponent& other ) = default;
		BillboardComponent( UUID id ) : AssetID( id ) {}
	};

	struct NavigationMeshSpecificationComponent
	{
		glm::vec3 Extent{};
		bool HasBuilt = false;

		NavigationMeshSpecificationComponent() = default;
		NavigationMeshSpecificationComponent( const NavigationMeshSpecificationComponent& other ) = default;
	};

	//
	// Internal component only added by the Scene system
	// upon calls to AttachToBone, removed when detached.
	// 
	// This component is not duplicatable and can not be added via the SceneHierarchyPanel.
	//
	struct BoneAttachmentInfoComponent
	{
		std::string AttachmentName;

		BoneAttachmentInfoComponent() = default;
		BoneAttachmentInfoComponent( const BoneAttachmentInfoComponent& other ) = default;
		BoneAttachmentInfoComponent( const std::string& rName ) : AttachmentName( rName ) {}
	};

	struct BehaviourTreeComponent
	{
		MemoryAssetDependency<AssetType::BehaviourTree> BehaviourTreeAssetID;

		BehaviourTreeComponent() = default;
		BehaviourTreeComponent( const BehaviourTreeComponent& other ) = default;
		BehaviourTreeComponent( AssetID assetID ) : BehaviourTreeAssetID( assetID ) {}
	};

	struct TextComponent
	{
		std::string Text;
		MemoryAssetDependency<AssetType::Font> FontAssetID;
		glm::vec4 Color = glm::one<glm::vec4>();
	};

	struct CameraShakeComponent
	{
		MemoryAssetDependency<AssetType::CameraShakeDescriptor> CameraShakeDescriptorID;

		// TODO: Think about this..., this object only exists during runtime,
		// but the reason why I've marked this as a "think about" is because
		// maybe we shouldn't store this value and have the scene manage everything,
		// but having the scene manage everything will introduce more overhead.
		// The lifetime of this object is guaranteed to be valid while this component
		// exists in the entity.
		Ref<CameraShakeInstance> CameraShakeInstance;

		CameraShakeComponent() = default;
		CameraShakeComponent( const CameraShakeComponent& other ) = default;
		CameraShakeComponent( AssetID assetID ) : CameraShakeDescriptorID( assetID ) {}
	};

	template<typename... V>
	struct ComponentGroup {};

	using AllComponents = ComponentGroup<TransformComponent, TagComponent, IdComponent, RelationshipComponent, PrefabComponent,
		StaticMeshComponent, SkeletalMeshComponent,
		DirectionalLightComponent, SkylightComponent, PointLightComponent,
		CameraComponent,
		BoxColliderComponent, SphereColliderComponent, CapsuleColliderComponent, RigidbodyComponent, CharacterMovementComponent,
		AudioPlayerComponent, AudioListenerComponent,
		BillboardComponent,
		NavigationMeshSpecificationComponent,
		BoneAttachmentInfoComponent,
		BehaviourTreeComponent,
		TextComponent,
		CameraShakeComponent>;

	// Without TagComponent, IdComponent, RelationshipComponent
	// We could use templates and concepts for this however that will add a new layer of complexity and ambiguity (and definitely not because I don't know how to).
	using AllDuplicatableComponents = ComponentGroup<TransformComponent, PrefabComponent,
		StaticMeshComponent, SkeletalMeshComponent,
		DirectionalLightComponent, SkylightComponent, PointLightComponent,
		CameraComponent,
		BoxColliderComponent, SphereColliderComponent, CapsuleColliderComponent, RigidbodyComponent, CharacterMovementComponent,
		AudioPlayerComponent, AudioListenerComponent,
		BillboardComponent,
		NavigationMeshSpecificationComponent,
		BehaviourTreeComponent,
		TextComponent,
		CameraShakeComponent>;
}

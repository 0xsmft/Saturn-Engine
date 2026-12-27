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

#include "Saturn/Vulkan/Material.h"
#include "Saturn/Asset/TextureSourceAsset.h"

#include "Asset.h"
#include "MaterialAssetShaderSource.h"

namespace Saturn {

	class StaticMesh;
	class SkeletalMesh;
	class Submesh;

	//
	// MaterialAsset
	// 
	// A MaterialAsset is an asset of a material.
	// No, really it's that simple.
	// 
	// MaterialAsset assets can be created from any material (in which the material can be at any set) however,
	// it is generally assumed that the material will be at set 0 and it is also assumed that the material is a Mesh shader.
	// 
	// If MaterialAsset is created not from a mesh shader than it must fulfill the following requirements:
	//  - must have a sampler2D in set n with the name u_AlbeoTexture 
	//  - must have a sampler2D in set n with the name u_NormalTexture 
	//  - must have a sampler2D in set n with the name u_MatallicTexture 
	//  - must have a sampler2D in set n with the name u_RoughnessTexture
	//  NB: n is the set in which the material is created from!
	//	NB: it only must fulfill the requirements if use intend to use any of the functions in class such as GetNormalMap() et al.
	// 
	// Access to the underlying material can be used with GetMaterial()
	//
	class MaterialAsset : public Asset
	{
	public:
		//
		// Create from base asset with a material specified and (optionally) a shader source specified
		// Most common ctor.
		//
		MaterialAsset( const Ref<Asset>& rBase, Ref<Material> material, const MaterialAssetShaderSource& rSource = {} );
	
		MaterialAsset( Ref<Material> material );

		virtual ~MaterialAsset();

		// Asset overrides
#if !defined(SAT_DIST)
		virtual void OnAssetDependencyReplace( AssetID oldID, AssetID newID ) override;
#endif

		virtual bool CanPurge() const override;

	public:
		// Texture
		Ref<Texture2D> GetAlbeoMap() const;
		Ref<Texture2D> GetNormalMap() const;
		Ref<Texture2D> GetMetallicMap() const;
		Ref<Texture2D> GetRoughnessMap() const;

		// Colors and values
		glm::vec3 GetAlbeoColor() const;
		bool IsUsingNormalMap() const;
		float GetRoughness() const;
		float GetMetalness() const;
		float GetEmissive() const;

		std::string& GetMaterialName() { return m_Material->GetName(); }
		const std::string& GetMaterialName() const { return m_Material->GetName(); }

		void SetAlbeoMap( const Ref<TextureSourceAsset> texture );
		void SetNormalMap( const Ref<TextureSourceAsset> texture );
		void SetMetallicMap( const Ref<TextureSourceAsset> texture );
		void SetRoughnessMap( const Ref<TextureSourceAsset> texture );

		void ResetAlbedoMap();
		void ResetNormalMap();
		void ResetMetallicMap();
		void ResetRoughnessMap();

		void SetAlbeoColor( const glm::vec3& color );
		void UseNormalMap( bool val );
		void SetRoughness( float val );
		void SetMetalness( float val );
		void SetEmissive( float val );

		Ref<Texture2D> GetResource( const std::string& rName );
		void SetResource( const std::string& rName, const Ref<Texture2D>& rTexture );

		template<typename Ty>
		Ty& Get( const std::string& rName ) 
		{
			return m_Material->Get< Ty >( rName );
		}

		template<typename Ty>
		void Set( const std::string& rName, const Ty& rValue )
		{
			m_ValuesChanged = true;

			m_Material->SetPC( rName, rValue );
		}
		
		void RT_Reset();

		// Updates Uniform buffers, texture and storage buffers.
		void RT_Update(
			const std::vector<std::vector<VkWriteDescriptorSet>>& rExtraWds );

		void RT_Bind( const std::vector<std::vector<VkWriteDescriptorSet>>& rStorageBufferWDS = std::vector<std::vector<VkWriteDescriptorSet>>() );

		Buffer GetPushConstantData() const { return m_Material->GetPushConstantData(); }

		Ref<Material> GetMaterial() const { return m_Material; }

		const MaterialAssetShaderSource& GetShaderSourceData() const { return m_ShaderSource; }

		void RT_ApplyChanges();
		void SetName( const std::string& rName ) { return m_Material->SetName( rName ); }

		void ForceUpdate();

	private:
		void Default();

	private:
		// Used by RawMaterialAssetSerialiser & Material asset viewer (node editor)
		void SetAlbeoMap( UUID AssetID );
		void SetNormalMap( UUID AssetID );
		void SetMetallicMap( UUID AssetID );
		void SetRoughnessMap( UUID AssetID );

		inline void MarkDirty() { m_ValuesChanged = true; }

		MaterialAssetShaderSource& GetShaderSourceData() { return m_ShaderSource; }

		Ref<Shader> GetShaderFromShaderSource();

	private:
		std::unordered_map< std::string, VkDescriptorImageInfo > m_TextureCache;
		std::unordered_map< std::string, Ref<Texture2D> > m_PendingTextureChanges;

		// A list of the texture source assets that we use,
		// this is kinda a bit hacky, but the material uses
		// Texture2Ds because it's part of the Renderer and
		// not the Asset system, this class is part of the
		// Asset system, so we hold a list of the assets we
		// use to ensure. It also helps stop these assets
		// from being purged as we'll keep the ref count
		// above 1.
		//
		// Index access:
		// 0 - Albedo
		// 1 - Normal
		// 2 - Metallic
		// 3 - Roughness
		//
		std::array< Ref<TextureSourceAsset>, 4llu > m_TextureSourceAssets{ nullptr };

		MaterialAssetShaderSource m_ShaderSource{};

		Ref<Material> m_Material = nullptr;

		bool m_ValuesChanged = false;

	private:
		friend class MaterialNodeEditorEvaluator;
		friend class MaterialOutputNode;
		friend class MaterialAssetViewer;
		friend class MaterialAssetSerialiser;
		friend class RawMaterialAssetSerialiser;
	};
	
	//
	// MaterialRegistry
	// 
	// A MaterialRegistry is a list of all materials that a mesh uses.
	// 
	// However, it's purpose changes depending on what it's used by.
	// 
	// If it's used by a mesh:
	//  - Then it stores the list of "master" material assets
	//	  Meshes that use any mesh will override the mesh.
	//  - Changes to this material registry will replicate
	//	  down to any mesh entities, so long as that slot has
	//    not been overridden.
	// 
	// If it's used by an entity with a mesh component:
	//	- Then it stores local overrides specific to that entity
	//  - On duplication an entirely new material registry is created
	//	  with the same properties as the source.
	// - Every mesh has it's own material registry, two entities must not
	//	 have the same material registry.
	// - On creation of a new mesh component the material registry is created
	//   from the asset.
	// 
	// It exists in every static/skeletal mesh and
	// every entity that has a StaticMeshComponent/SkeletalMeshComponent.
	//
	class MaterialRegistry : public RefTarget
	{
	public:
		// Create empty.
		MaterialRegistry();
		
		// Create from the static meshes material registry.
		MaterialRegistry( const Ref<StaticMesh>& mesh );
		
		// Create from the skeletal meshes material registry.
		MaterialRegistry( const Ref<SkeletalMesh>& mesh );
		
		virtual ~MaterialRegistry();

		//
		// Copy from another material registry
		//
		// Used during serialisation and when duplicating
		// entities.
		//
		void Copy( const Ref<MaterialRegistry> src );

		void AddAsset( uint32_t index );
		void AddAsset( const Ref<MaterialAsset>& rAsset );

		Ref<MaterialAsset> GetAsset( AssetID id );

		void SetMaterial( uint32_t index, AssetID id );
		void SetMaterialNoOvr( uint32_t index, AssetID id );

		void ResetMaterial( uint32_t index, Ref<MaterialRegistry> srcRegistry );
	
		std::vector< Ref<MaterialAsset> >& GetMaterialAssets() { return m_Materials; }
		const std::vector< Ref<MaterialAsset> >& GetMaterialAssets() const { return m_Materials; }

		UUID GetID() { return m_ID; }
		const UUID GetID() const { return m_ID; }

		bool HasOverrides( uint32_t index ) const { return m_HasOverridden[ index ]; }
		bool HasAnyOverrides() const;
		void SetOverrides( uint32_t index, bool val ) { m_HasOverridden[ index ] = val; }

	public:
		static void Serialise( const MaterialRegistry& rRegistry, std::ofstream& rStream );
		static void Serialise( const Ref<MaterialRegistry>& rRegistry, std::ofstream& rStream );
		
		static void Deserialise( Ref<MaterialRegistry>& rRegistry, std::istream& rStream );

	private:
		void SetMaterial( uint32_t index, Ref<MaterialAsset> material );

	private:
		std::vector< Ref<MaterialAsset> > m_Materials;
		// 0 or 1, if a material in the index has been overriden,
		// please never replace this with std::vector<bool>
		std::vector<uint8_t> m_HasOverridden;

		// We want to keep an ID so this is unique to any other material registry.
		// But really it's because I want to use in the hash function for StaticMeshKey.
		UUID m_ID;
	private:
		friend class MaterialAsset;
		friend class StaticMesh;
		friend class SkeletalMesh;
		friend class StaticMeshAssetSerialiser;
		friend class SkeletalMeshAssetSerialiser;
	};
}

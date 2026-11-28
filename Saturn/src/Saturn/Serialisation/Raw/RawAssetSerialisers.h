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

#include "Saturn/Asset/Asset.h"

namespace Saturn {

	class RawAssetSerialiser
	{
	public:
        virtual ~RawAssetSerialiser() = default;
        
		virtual bool DumpAndWriteToVFS( const Ref<Asset>& rAsset ) const = 0;
		[[nodiscard]] virtual bool TryLoadData( Ref<Asset>& rAsset ) const = 0;
	};

	class RawMaterialAssetSerialiser : public RawAssetSerialiser
	{
	public:
		virtual bool DumpAndWriteToVFS( const Ref<Asset>& rAsset ) const override;
		[[nodiscard]] virtual bool TryLoadData( Ref<Asset>& rAsset ) const override;
	};

	class RawPrefabSerialiser : public RawAssetSerialiser
	{
	public:
		virtual bool DumpAndWriteToVFS( const Ref<Asset>& rAsset ) const override;
		[[nodiscard]] virtual bool TryLoadData( Ref<Asset>& rAsset ) const override;
	};

	class RawSkeletonAssetSerialiser : public RawAssetSerialiser 
	{
	public:
		virtual bool DumpAndWriteToVFS( const Ref<Asset>& rAsset ) const override;
		[[nodiscard]] virtual bool TryLoadData( Ref<Asset>& rAsset ) const override;
	};

	class RawStaticMeshAssetSerialiser : public RawAssetSerialiser
	{
	public:
		virtual bool DumpAndWriteToVFS( const Ref<Asset>& rAsset ) const override;	
		[[nodiscard]] virtual bool TryLoadData( Ref<Asset>& rAsset ) const override;
	};

	class RawSkeletalMeshAssetSerialiser : public RawAssetSerialiser
	{
	public:
		virtual bool DumpAndWriteToVFS( const Ref<Asset>& rAsset ) const override;
		[[nodiscard]] virtual bool TryLoadData( Ref<Asset>& rAsset ) const override;
	};

	class RawPhysicsMaterialAssetSerialiser : public RawAssetSerialiser
	{
	public:
		virtual bool DumpAndWriteToVFS( const Ref<Asset>& rAsset ) const override;
		[[nodiscard]] virtual bool TryLoadData( Ref<Asset>& rAsset ) const override;
	};

	class RawSoundSpecAssetSerialiser : public RawAssetSerialiser
	{
	public:
		virtual bool DumpAndWriteToVFS( const Ref<Asset>& rAsset ) const override;
		[[nodiscard]] virtual bool TryLoadData( Ref<Asset>& rAsset ) const override;
	};

	class RawTextureSourceAssetSerialiser : public RawAssetSerialiser
	{
	public:
		virtual bool DumpAndWriteToVFS( const Ref<Asset>& rAsset ) const override;	
		[[nodiscard]] virtual bool TryLoadData( Ref<Asset>& rAsset ) const override;
	};

	class RawBlackboardSpecSerialiser : public RawAssetSerialiser
	{
	public:
		virtual bool DumpAndWriteToVFS( const Ref<Asset>& rAsset ) const override;
		[[nodiscard]] virtual bool TryLoadData( Ref<Asset>& rAsset ) const override;
	};

	class RawSkeletalAnimationSerialiser : public RawAssetSerialiser
	{
	public:
		virtual bool DumpAndWriteToVFS( const Ref<Asset>& rAsset ) const override;
		[[nodiscard]] virtual bool TryLoadData( Ref<Asset>& rAsset ) const override;
	};

	class RawFontSerialiser : public RawAssetSerialiser
	{
	public:
		virtual bool DumpAndWriteToVFS( const Ref<Asset>& rAsset ) const override;
		[[nodiscard]] virtual bool TryLoadData( Ref<Asset>& rAsset ) const override;
	};

	class RawAluraStylingProfileSerialiser : public RawAssetSerialiser
	{
	public:
		virtual bool DumpAndWriteToVFS( const Ref<Asset>& rAsset ) const override;
		[[nodiscard]] virtual bool TryLoadData( Ref<Asset>& rAsset ) const override;
	};

	class RawPhysicsSurfaceRegistryAssetSerialiser : public RawAssetSerialiser
	{
	public:
		virtual bool DumpAndWriteToVFS( const Ref<Asset>& rAsset ) const override;
		[[nodiscard]] virtual bool TryLoadData( Ref<Asset>& rAsset ) const override;
	};

	class RawLocalisationTableAssetSerialiser : public RawAssetSerialiser
	{
	public:
		virtual bool DumpAndWriteToVFS( const Ref<Asset>& rAsset ) const override;
		[[nodiscard]] virtual bool TryLoadData( Ref<Asset>& rAsset ) const override;
	};

	class RawCameraShakeDescriptorAssetSerialiser : public RawAssetSerialiser
	{
	public:
		virtual bool DumpAndWriteToVFS( const Ref<Asset>& rAsset ) const override;
		[[nodiscard]] virtual bool TryLoadData( Ref<Asset>& rAsset ) const override;
	};

}


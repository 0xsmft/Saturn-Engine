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
#include "JumpList.h"

#if defined(SAT_PLATFORM_WINDOWS)
#include <ShlObj.h>
#include <propkey.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;
#endif

namespace Saturn {

#if defined(SAT_PLATFORM_WINDOWS)
	static ComPtr<IShellLink> Win32_CreateShellLink( 
		const std::filesystem::path& rEditorPath, 
		const std::filesystem::path& rProjectPath, 
		const std::wstring& rArguments )
	{
		ComPtr<IShellLinkW> link;
		if( FAILED( ::CoCreateInstance( CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS( &link ) ) ) )
			return nullptr;

		link->SetPath( rEditorPath.c_str() );
		link->SetArguments( rArguments.c_str() );
		link->SetWorkingDirectory( std::filesystem::current_path().c_str() );
		// Tooltip
		link->SetDescription( rProjectPath.c_str() ); 
		link->SetIconLocation( rEditorPath.c_str(), 0 );

		ComPtr<IPropertyStore> properties;
		if( FAILED( link.As( &properties ) ) )
			return nullptr;

		const std::wstring name = rProjectPath.stem().wstring();

		PROPVARIANT title{};
		title.vt = VT_LPWSTR;
		// SetValue makes a copy.
		title.pwszVal = const_cast< wchar_t* >( name.c_str() ); 

		if( FAILED( properties->SetValue( PKEY_Title, title ) ) || FAILED( properties->Commit() ) )
			return nullptr;

		return link;
	}

	static void Win32_ActaullyBuild( const std::deque<std::filesystem::path>& rFiles )
	{
		wchar_t thisProgramPath[ MAX_PATH ]{};
		::GetModuleFileNameW( nullptr, thisProgramPath, MAX_PATH );

		ComPtr<ICustomDestinationList> list;
		if( FAILED( ::CoCreateInstance( CLSID_DestinationList, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS( &list ) ) ) )
			return;

		UINT maxSlots = 0;
		ComPtr<IObjectArray> removed;
		if( FAILED( list->BeginList( &maxSlots, IID_PPV_ARGS( &removed ) ) ) )
			return;

		// If the user removed from item the list, 
		// Windows rejects the whole category if they are added back.
		// because ofc thats just what we want.
		std::vector<std::wstring> removedArguments;

		UINT removedCount = 0;
		removed->GetCount( &removedCount );

		for( UINT i = 0; i < removedCount; ++i )
		{
			ComPtr<IShellLinkW> link;
			wchar_t arguments[ 2048 ]{};

			if( SUCCEEDED( removed->GetAt( i, IID_PPV_ARGS( &link ) ) ) && SUCCEEDED( link->GetArguments( arguments, 2048 ) ) )
				removedArguments.emplace_back( arguments );
		}

		ComPtr<IObjectCollection> items;
		if( FAILED( ::CoCreateInstance( CLSID_EnumerableObjectCollection, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS( &items ) ) ) )
			return;

		for( const auto& rProjectPath : rFiles )
		{
			// Quoted just for safety.
			const std::wstring arguments = L"\"" + rProjectPath.wstring() + L"\"";

			// Filter out removed lists to avoid Windows
			// being a bitch and rejecting the whole
			// category.
			if( std::find( removedArguments.begin(), removedArguments.end(), arguments ) != removedArguments.end() )
				continue;

			if( const auto link = Win32_CreateShellLink( thisProgramPath, rProjectPath, arguments ) )
				items->AddObject( link.Get() );
		}

		UINT itemCount = 0;
		items->GetCount( &itemCount );

		if( itemCount > 0 )
			list->AppendCategory( L"Recent", items.Get() );

		list->CommitList();
	}

	static void Win32_BuildJumpList( const std::deque<std::filesystem::path>& rFiles )
	{
		const auto result = ::CoInitializeEx( nullptr, COINIT_APARTMENTTHREADED );

		Win32_ActaullyBuild( rFiles );

		if( SUCCEEDED( result ) )
			::CoUninitialize();
	}
#endif

	void WindowsJumpList::UpdateJumpList( const std::deque<std::filesystem::path>& rFiles )
	{
#if defined(SAT_PLATFORM_WINDOWS)
		Win32_BuildJumpList( rFiles );
#endif
	}

}

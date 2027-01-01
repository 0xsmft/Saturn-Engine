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
#include "ErrorDialog.h"

#if defined( SAT_PLATFORM_WINDOWS )
#include <Windows.h>
#elif defined( SAT_PLATFORM_MACOS )
#include "MacOSAuxiliary/MacOSAuxiliary.h"
#elif defined( SAT_PLATFORM_LINUX )
#include <unistd.h>
#include <sys/wait.h>
#endif

namespace Saturn::Core {

#if defined(SAT_PLATFORM_LINUX)
	int Linux_TryToOpenMsgBox( const std::string& rTitle, const std::string& rText ) 
	{
		const auto runDialogProcess = []( std::string_view process, std::vector<const char*> rArgs ) -> int
		{
			rArgs.insert( rArgs.begin(), process.data() );
			// Null terminator.
			rArgs.push_back( nullptr );

			pid_t newPid = ::fork();

			if( newPid == 0 ) 
			{
				// I hate this fucking const_cast! SHITTT
				::execvp( process.data(), const_cast<char* const*>( rArgs.data() ) );
				::_exit( 127 );				
			}

			if( newPid < 0 ) return -1;

			int status = 0;
			::waitpid( newPid, &status, 0 );
			int code = WIFEXITED( status ) ? WEXITSTATUS( status ) : -1;

			return code == 127 ? -1 : code;
		};

		// Yeah thanks linux for making this so fucking
		// hard to open a message box.

		// Attempt kdialog first...
		int result = runDialogProcess( "kdialog", { "--title", rTitle.c_str(), "--error", rText.c_str() } );
		if( result != -1 ) return result;

		// Attempt zenity first...
		result = runDialogProcess( "zenity", { "--error --no-markup", "--title", rTitle.c_str(), "--text", rText.c_str() } );
		if( result != -1 ) return result;

		// If we get here then zentiy and kdialog failed so we will just return.
		// TODO: Maybe we should print
		//       However, ShowErrorDialogBox is only called when a verify fails.
		return 0;
	}
#endif

	int ShowErrorDialogBox( const std::string& rTitle, const std::string& rText )
	{
#if defined(SAT_PLATFORM_WINDOWS)
		return MessageBoxA( nullptr, rText.data(), rTitle.data(), MB_ICONSTOP | MB_OK );
#elif defined(SAT_PLATFORM_MACOS)
		Auxiliary::MacOS::ShowErrorDialogBox( rTitle, rText );
		return 0;
#elif defined(SAT_PLATFORM_LINUX)
		return Linux_TryToOpenMsgBox( rTitle, rText );
#endif
	}

	[[noreturn]] void ShowErrorDialogBoxAndTerminate( const std::string& rTitle, const std::string& rText, bool Terminate )
	{
#if defined(SAT_PLATFORM_WINDOWS)
		MessageBoxA( nullptr, rText.data(), rTitle.data(), MB_ICONSTOP | MB_OK );
#elif defined(SAT_PLATFORM_MACOS)
		Auxiliary::MacOS::ShowErrorDialogBox( rTitle, rText );
#elif defined(SAT_PLATFORM_LINUX)
		Linux_TryToOpenMsgBox( rTitle, rText );
#endif
		std::exit( 1 );
		std::unreachable();
	}
	
}

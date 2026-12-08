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
#include <string>
#include <locale>

namespace Saturn {

	namespace Auxiliary {

		inline std::wstring ConvertString( const std::string& str )
		{
#if defined(SAT_PLAFORM_WINDOWS) || defined(SAT_WINDOWS) || defined(_WIN32)
			int len = MultiByteToWideChar( CP_UTF8, 0, str.c_str(), -1, NULL, 0 );

			std::wstring result( len, L'\0' );

			MultiByteToWideChar( CP_UTF8, 0, str.c_str(), -1, &result[ 0 ], len );

			return result;
#else
			std::wstring result;
			result.reserve( str.size() );

			const size_t size = str.size();
			size_t i = 0;

			while( i < size )
			{
				const unsigned char lead = static_cast<unsigned char>( str[ i ] );

				uint32_t cp = 0;
				size_t length = 0;
				uint32_t minimum = 0;

				if( lead < 0x80 )                { cp = lead;        length = 1; minimum = 0; }
				else if( ( lead & 0xE0 ) == 0xC0 ) { cp = lead & 0x1F; length = 2; minimum = 0x80; }
				else if( ( lead & 0xF0 ) == 0xE0 ) { cp = lead & 0x0F; length = 3; minimum = 0x800; }
				else if( ( lead & 0xF8 ) == 0xF0 ) { cp = lead & 0x07; length = 4; minimum = 0x10000; }
				else
				{
					result.push_back( static_cast<wchar_t>( 0xFFFD ) );
					i++;
					continue;
				}

				size_t consumed = 1;
				bool valid = true;

				for( ; consumed < length; consumed++ )
				{
					if( i + consumed >= size )
					{
						valid = false;
						break;
					}

					const unsigned char cont = static_cast<unsigned char>( str[ i + consumed ] );
					if( ( cont & 0xC0 ) != 0x80 )
					{
						valid = false;
						break;
					}

					cp = ( cp << 6 ) | ( cont & 0x3F );
				}

				// Reject truncated, overlong, surrogate and out of range sequences.
				if( !valid || cp < minimum || cp > 0x10FFFF || ( cp >= 0xD800 && cp <= 0xDFFF ) )
					cp = 0xFFFD;

				result.push_back( static_cast<wchar_t>( cp ) );
				i += consumed;
			}

			return result;
#endif
		}

		inline std::string ConvertWString( const std::wstring& str ) 
		{
#if defined(SAT_PLAFORM_WINDOWS) || defined(SAT_WINDOWS) || defined(_WIN32)
			int len = WideCharToMultiByte( CP_UTF8, 0, str.c_str(), -1, NULL, 0, NULL, NULL );

			std::string result( len, '\0' );

			WideCharToMultiByte( CP_UTF8, 0, str.c_str(), -1, &result[ 0 ], len, NULL, NULL );

			return result;
#else
			std::string result;
			result.reserve( str.size() );

			for( const wchar_t wc : str )
			{
				uint32_t cp = static_cast<uint32_t>( wc );

				if( cp > 0x10FFFF || ( cp >= 0xD800 && cp <= 0xDFFF ) )
					cp = 0xFFFD;

				if( cp < 0x80 )
				{
					result.push_back( static_cast<char>( cp ) );
				}
				else if( cp < 0x800 )
				{
					result.push_back( static_cast<char>( 0xC0 | ( cp >> 6 ) ) );
					result.push_back( static_cast<char>( 0x80 | ( cp & 0x3F ) ) );
				}
				else if( cp < 0x10000 )
				{
					result.push_back( static_cast<char>( 0xE0 | ( cp >> 12 ) ) );
					result.push_back( static_cast<char>( 0x80 | ( ( cp >> 6 ) & 0x3F ) ) );
					result.push_back( static_cast<char>( 0x80 | ( cp & 0x3F ) ) );
				}
				else
				{
					result.push_back( static_cast<char>( 0xF0 | ( cp >> 18 ) ) );
					result.push_back( static_cast<char>( 0x80 | ( ( cp >> 12 ) & 0x3F ) ) );
					result.push_back( static_cast<char>( 0x80 | ( ( cp >> 6 ) & 0x3F ) ) );
					result.push_back( static_cast<char>( 0x80 | ( cp & 0x3F ) ) );
				}
			}

			return result;
#endif
		}

		inline void CovertStrToUpper( std::string& rName ) 
		{
			std::transform( rName.cbegin(), rName.cend(), rName.begin(), ::toupper );
		}
	}
}

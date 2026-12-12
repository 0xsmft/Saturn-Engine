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

namespace Saturn::Auxiliary {

	//
	// FilesystemPathAuxiliary
	// 
	// Helper class for checking if a file path
	// is valid.
	//
	class FilesystemPathAuxiliary
	{
	public:
		//
		// This tests if a filesystem path contains invalid characters or an invalid name.
		// 
		// On windows it will also test for CON, AUX, NUL etc
		// 
		// And yes I'm sorry for using a regex.
		// 
		// @returns true if it's valid.
		//
		static bool IsPathValid( const std::filesystem::path& rPath );

		//
		// See docs for IsPathValid
		// 
		// Tests if a string is valid,
		// for use in a path/name.
		//
		static bool IsStringValid( const std::string& rString );

		//
		// Same as above but can allow for empty names
		//
		static bool IsStringValidAllowEmpty( const std::string& rString );
	};

}

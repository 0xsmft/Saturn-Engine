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

#define SAT_ARRAYSIZE( x ) ( ( int ) ( sizeof( x ) / sizeof( *( x ) ) ) )

#define SAT_BIND_EVENT_FN(fn) [this](auto&&... args) -> decltype(auto) { return this->fn(std::forward<decltype(args)>(args)...); }

template<typename Ty>
consteval auto BIT( Ty x ) { return 1 << x; }

//////////////////////////////////////////////////////////////////////////
// CONCAT
#define SAT_CONTACT_INNER(x,y) x##y
#define SAT_CONTACT(x,y) SAT_CONTACT_INNER(x,y)

#define SAT_CONTACT_THREE_INNER(x,y,z) x##y##z
#define SAT_CONTACT_THREE(x,y,z) SAT_CONTACT_THREE_INNER(x,y,z)

namespace Saturn::Core {

	inline void BreakDebug()
	{
	#if defined( _WIN32 )
		__debugbreak();
	#else
		raise( SIGTRAP );
	#endif // _MSC_VER
	}

}

constexpr unsigned int MAX_FRAMES_IN_FLIGHT = 3u;
constexpr unsigned int SK_MAX_BONES = 100u;

#if defined( SAT_DEBUG ) || defined( SAT_RELEASE )
#define SAT_SINGLETON_LAZY( x ) static inline x& Get() { return *SingletonStorage::GetOrCreateSingleton<x>(); }
#else
#define SAT_SINGLETON_LAZY( x ) static inline x& Get() { static x _; return _; }
#endif

#define SAT_DISABLE_COPY( x ) x( const x& ) = delete; x& operator=( const x& ) = delete

#include "Versioning.h"

// Inject asserts
#define __CORE_INCLUDED__
#include "Asserts.h"
#include "Verifies.h"

// Common includes
#include "Timestep.h"
#include "Ref.h"
#include "SingletonStorage.h"
#include "Platform.h"
#include "Passkey.h"
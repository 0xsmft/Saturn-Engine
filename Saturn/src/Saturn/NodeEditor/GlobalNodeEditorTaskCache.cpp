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
#include "GlobalNodeEditorTaskCache.h"

namespace Saturn {

	GlobalNodeEditorTaskCache::GlobalNodeEditorTaskCache()
	{
	}

	GlobalNodeEditorTaskCache::~GlobalNodeEditorTaskCache()
	{
		ClearAll();
	}

	void GlobalNodeEditorTaskCache::ClearAll()
	{
		m_Caches.clear();
	}

	NodeTaskCache& GlobalNodeEditorTaskCache::GetTaskCache( UUID graphID )
	{
		auto itr = m_Caches.find( graphID );
		SAT_CORE_ASSERT( itr != m_Caches.end() );

		return itr->second;
	}

	NodeTaskCache& GlobalNodeEditorTaskCache::GetOrCreateTaskCache( UUID graphID )
	{
		auto itr = m_Caches.find( graphID );
		if( itr == m_Caches.end() )
		{
			m_Caches.try_emplace( graphID );
		}

		return m_Caches[ graphID ];
	}

	bool GlobalNodeEditorTaskCache::DoesTaskCacheExist( UUID graphID ) const
	{
		return m_Caches.contains( graphID );
	}

}

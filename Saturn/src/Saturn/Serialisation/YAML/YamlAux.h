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

#include <yaml-cpp/yaml.h>

#include <glm/glm.hpp>
#include <glm/gtx/quaternion.hpp>
#include <bitset>

namespace YAML {

	template<>
	struct convert<glm::vec2>
	{
		static Node encode( const glm::vec2& rhs )
		{
			Node node;

			node.push_back( rhs.x );
			node.push_back( rhs.y );

			return node;
		}

		static bool decode( const Node& node, glm::vec2& rhs )
		{
			if( !node.IsSequence() || node.size() != 2 )
				return false;

			rhs.x = node[ 0 ].as<float>();
			rhs.y = node[ 1 ].as<float>();

			return true;
		}
	};

	template<>
	struct convert<glm::vec3>
	{
		static Node encode( const glm::vec3& rhs )
		{
			Node node;

			node.push_back( rhs.x );
			node.push_back( rhs.y );
			node.push_back( rhs.z );

			return node;
		}

		static bool decode( const Node& node, glm::vec3& rhs )
		{
			if( !node.IsSequence() || node.size() != 3 )
				return false;

			rhs.x = node[ 0 ].as<float>();
			rhs.y = node[ 1 ].as<float>();
			rhs.z = node[ 2 ].as<float>();

			return true;
		}
	};

	template<>
	struct convert<glm::vec4>
	{
		static Node encode( const glm::vec4& rhs )
		{
			Node node;

			node.push_back( rhs.x );
			node.push_back( rhs.y );
			node.push_back( rhs.z );
			node.push_back( rhs.w );

			return node;
		}

		static bool decode( const Node& node, glm::vec4& rhs )
		{
			if( !node.IsSequence() || node.size() != 4 )
				return false;

			rhs.x = node[ 0 ].as<float>();
			rhs.y = node[ 1 ].as<float>();
			rhs.z = node[ 2 ].as<float>();
			rhs.w = node[ 3 ].as<float>();

			return true;
		}
	};

	template<>
	struct convert<glm::quat>
	{
		static Node encode( const glm::quat& rhs )
		{
			Node node;

			node.push_back( rhs.x );
			node.push_back( rhs.y );
			node.push_back( rhs.z );
			node.push_back( rhs.w );

			return node;
		}

		static bool decode( const Node& node, glm::quat& rhs )
		{
			if( !node.IsSequence() || node.size() != 4 )
				return false;

			rhs.x = node[ 0 ].as<float>();
			rhs.y = node[ 1 ].as<float>();
			rhs.z = node[ 2 ].as<float>();
			rhs.w = node[ 3 ].as<float>();

			return true;
		}
	};

	template<>
	struct convert<glm::mat4>
	{
		static Node encode( const glm::mat4& rhs )
		{
			Node node;

			node.push_back( convert<glm::vec4>::encode( rhs[ 0 ] ) );
			node.push_back( convert<glm::vec4>::encode( rhs[ 1 ] ) );
			node.push_back( convert<glm::vec4>::encode( rhs[ 2 ] ) );
			node.push_back( convert<glm::vec4>::encode( rhs[ 3 ] ) );

			return node;
		}

		static bool decode( const Node& node, glm::mat4& rhs )
		{
			if( !node.IsSequence() || node.size() != 4 )
				return false;

			rhs[ 0 ] = node[ 0 ].as<glm::vec4>();
			rhs[ 1 ] = node[ 0 ].as<glm::vec4>();
			rhs[ 2 ] = node[ 0 ].as<glm::vec4>();
			rhs[ 3 ] = node[ 0 ].as<glm::vec4>();

			return true;
		}
	};

	template <>
	struct convert<std::filesystem::path>
	{
		static Node encode( std::filesystem::path rhs )
		{
			return Node( rhs.string() );
		}

		static bool decode( const Node& node, std::filesystem::path& rhs )
		{
			rhs = node.as<std::string>();

			return true;
		}
	};

	template <size_t TElementsCount>
	struct convert<std::bitset<TElementsCount>>
	{
		static Node encode( const std::bitset<TElementsCount>& rhs )
		{
			Node node( rhs );

			using ArrayValue = std::conditional_t< TElementsCount <= sizeof( unsigned long ) * ( sizeof( char ) * 8 ), unsigned long, unsigned long long >;

			for( size_t i = 0llu; i < TElementsCount; ++i )
			{
				node.push_back( static_cast< ArrayValue >( rhs[ i ] ) );
			}
		}

		static bool decode( const Node& node, std::bitset<TElementsCount>& rhs )
		{
			if( !node.IsSequence() || node.size() != TElementsCount )
				return false;

			using ArrayValue = std::conditional_t< TElementsCount <= sizeof( unsigned long ) * ( sizeof( char ) * 8 ), unsigned long, unsigned long long >;

			for( size_t i = 0llu; i < TElementsCount; ++i )
			{
				rhs[ i ] = node[ i ].as<ArrayValue>();
			}

			return true;
		}
	};

	inline Emitter& operator<<( Emitter& emitter, const std::filesystem::path& v )
	{
		return emitter.Write( v.string() );
	}

	inline Emitter& operator<<( Emitter& out, const glm::vec3& vec )
	{
		out << Flow;
		out << BeginSeq << vec.x << vec.y << vec.z << EndSeq;
		return out;
	}

	inline Emitter& operator<<( Emitter& out, const glm::quat& vec )
	{
		out << Flow;
		out << BeginSeq << vec.x << vec.y << vec.z << vec.w << EndSeq;
		return out;
	}

	inline Emitter& operator<<( Emitter& out, const glm::mat4& vec )
	{
		out << Flow;
		out << BeginSeq << vec[ 0 ] << vec[ 1 ] << vec[ 2 ] << vec[ 3 ] << EndSeq;
		return out;
	}

	inline Emitter& operator<<( Emitter& out, const glm::vec2& vec )
	{
		out << Flow;
		out << BeginSeq << vec.x << vec.y << EndSeq;
		return out;
	}

	inline Emitter& operator<<( Emitter& out, const glm::vec4& vec )
	{
		out << Flow;
		out << BeginSeq << vec.x << vec.y << vec.z << vec.w << EndSeq;
		return out;
	}

	template<size_t TElementsCount>
	inline Emitter& operator<<( Emitter& out, const std::bitset<TElementsCount>& rBitset )
	{
		out << Flow;
		out << BeginSeq;
		
		using ArrayValue = std::conditional_t< TElementsCount <= sizeof( unsigned long ) * ( sizeof( char ) * 8 ), unsigned long, unsigned long long >;

		for( size_t i = 0; i < rBitset.size(); ++i )
		{
			out << static_cast<ArrayValue>( rBitset[ i ] );
		}

		out << EndSeq;
		return out;
	}

}

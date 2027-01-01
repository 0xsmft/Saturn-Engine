/********************************************************************************************
*                                                                                           *
*                                                                                           *
*                                                                                           *
* MIT License                                                                               *
*                                                                                           *
* Copyright (c) 2020 - 2025 BEAST                                                           *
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

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/ObjectLayer.h>

namespace Saturn {

	// Default layer bit index for non moving objects.
	static constexpr JPH::ObjectLayer kDefaultObjectLayer = JPH::ObjectLayer( 0 );
	
	// Default layer bit index for moving objects.
	static constexpr JPH::ObjectLayer kDefaultObjectLayerMoving = JPH::ObjectLayer( 1 );
	
	static constexpr u32 kMaxPhysicsLayers = 32u;
	static constexpr u32 kMaxCustomPhysicsLayers = kMaxPhysicsLayers;

	//
	// PhysicsLayer
	// 
	// A physics layer is a way to allow/block
	// other physics layer's from colliding to this layer.
	// 
	// In this implementation PhysicsLayer stores the bit index,
	// and a bitset of what it should and shouldn't collide with.
	// 
	// For example:
	// If we are bit index 0 and in this case we have an 8-bit 
	// layer mask, lets say we collide with layer 2 and 4
	// the layer mask for bit index 0 would look like:
	// 
	// 7 6 5 4 3 2 1 0
	// 0 0 0 1 0 1 0 1
	//
	// and lets say bit index 4 also collides with us:
	// 
	// 7 6 5 4 3 2 1 0
	// 0 0 0 1 0 0 0 1
	// 
	// these bits are then tested against each other.
	// 
	// By default all layers collide with themselves.
	//
	struct PhysicsLayer
	{
		std::string Name;

		// Who we can/can't collide with.
		std::bitset<32> LayerMask{ 0u };
		
		// Bit index, 0-31
		JPH::ObjectLayer PhysLayer = JPH::cObjectLayerInvalid;

		bool operator==( const PhysicsLayer& rOther )
		{
			return Name == rOther.Name && PhysLayer == rOther.PhysLayer && LayerMask == rOther.LayerMask;
		}

		bool operator==( const PhysicsLayer& rOther ) const
		{
			return Name == rOther.Name && PhysLayer == rOther.PhysLayer && LayerMask == rOther.LayerMask;
		}
	};

}

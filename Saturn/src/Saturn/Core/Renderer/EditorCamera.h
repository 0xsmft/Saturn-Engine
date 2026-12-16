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

#include "Saturn/Core/Timestep.h"
#include "Saturn/Core/Ruby/RubyEvent.h"
#include "Camera.h"

namespace Saturn {

	enum class CameraMode
	{
		None, 
		Flycam, 
		Arcball
	};

	class EditorCamera : public Camera
	{
	public:
		EditorCamera() = default;
		EditorCamera( const float Fov, const float Width, const float Height, const float NearPlane, const float FarPlane );
		virtual ~EditorCamera() = default;

		void OnUpdate( Timestep ts );

		void Focus( const glm::vec3& focusPoint );
		void OnEvent( Event& event );
	
		void UpdateCameraView();

		CameraMode GetCurrentMode() const { return m_CameraMode; }

		inline float GetDistance() const { return m_Distance; }

		// Snaps straight to the distance
		inline void SetDistance( float distance ) { m_Distance = distance; m_TargetDistance = distance; }

		const glm::vec3& GetFocalPoint() const { return m_FocalPoint; }

		inline void SetViewportSize( uint32_t width, uint32_t height )
		{ 
			if( m_ViewportWidth == width || m_ViewportHeight == height )
				return;
			
			SetProjectionMatrix( 45.0f, ( float ) width, ( float ) height, 0.1f, 1000.0f );
		}

		const glm::mat4& ViewMatrix() const { return m_ViewMatrix; }
		glm::mat4 ViewProjection() const { return m_Projection * m_ViewMatrix; }

		const glm::vec3& GetRotation() const { return m_Rotation; }
		const glm::vec3& GetPosition() const { return m_Position; }

		void SetPosition( const glm::vec3& rPosition );
		void SetRotation( const glm::vec3& rRotation ) { m_Rotation = rRotation; }

		float GetPitch() const { return m_Pitch; }
		float GetYaw() const { return m_Yaw; }
		float GetCameraSpeed() const;

		bool IsSmoothingEnabled() const { return m_SmoothingEnabled; }
		void SetSmoothingEnabled( bool enabled ) { m_SmoothingEnabled = enabled; }

		float GetMovementSmoothing() const { return m_MovementSmoothing; }
		float GetRotationSmoothing() const { return m_RotationSmoothing; }
		float GetZoomSmoothing() const { return m_ZoomSmoothing; }

		void SetMovementSmoothing( float val ) { m_MovementSmoothing = val; }
		void SetRotationSmoothing( float val ) { m_RotationSmoothing = val; }
		void SetZoomSmoothing( float val ) { m_ZoomSmoothing = val; }
	private:
		bool OnMouseScroll( RubyMouseScrollEvent& e );

		void MousePan( const glm::vec2& delta );
		void MouseRotate( const glm::vec2& delta );
		void MouseZoom( float delta );

		glm::vec3 CalculatePosition() const;

		std::pair<float, float> PanSpeed() const;
		float RotationSpeed() const;
		float ZoomSpeed() const;
	private:
		glm::mat4 m_ViewMatrix;
		glm::vec3 m_FocalPoint;

		bool m_Panning, m_Rotating;
		bool  m_SmoothingEnabled = true;
		glm::vec2 m_InitialMousePosition{};
		glm::vec3 m_InitialFocalPoint, m_InitialRotation;

		float m_Distance = 1.0f;
		float m_NormalSpeed = 0.002f;

		// Smoothing state.
		float m_TargetDistance = 1.0f;
		float m_PendingYaw = 0.0f;
		float m_PendingPitch = 0.0f;
		float m_MovementSmoothing = 10.0f;
		float m_RotationSmoothing = 25.0f;
		float m_ZoomSmoothing = 12.0f;

		CameraMode m_CameraMode = CameraMode::Arcball;

		float m_MinFocusDistance = 100.0f;

		constexpr static float kMinSpeed = 0.0005f, kMaxSpeed = 2.0f;

		// Closest the zoom gets to the focal point.
		constexpr static float kMinZoomDistance = 1.0f;

		// Just short of 90 degrees down/up,
		// so the view never flips over.
		// ~89 degrees
		constexpr static float kMaxPitchRad = 1.5533f; 

		// Fly speed per second.
		constexpr static float kFlySpeedScale = 5000.0f;

		constexpr static float kLookSensitivity = 2.5f;

	private:
		friend class EditorLayer;
	};

}

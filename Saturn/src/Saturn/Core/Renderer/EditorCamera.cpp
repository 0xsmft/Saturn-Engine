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
#include "EditorCamera.h"

#include "Saturn/Core/Input.h"
#include "Saturn/Core/App.h"

#include <glm/glm.hpp>

#include <glm/gtx/quaternion.hpp>

constexpr auto SAT_PI = glm::pi<float>();

namespace Saturn {

	EditorCamera::EditorCamera( const float Fov, const float Width, const float Height, const float NearPlane, const float FarPlane )
		: Camera( Fov, Width, Height, NearPlane, FarPlane ), m_FocalPoint( 0.0f )
	{
		const glm::vec3 position = { -5, 5, 5 };
		m_Distance = glm::distance( position, m_FocalPoint );
		m_TargetDistance = m_Distance;

		m_Yaw = 3.0f * ( float ) SAT_PI / 4.0f;
		m_Pitch = SAT_PI / 4.0f;

		m_Position = CalculatePosition();
		UpdateCameraView();
	}

	static void DisableMouse()
	{
		Input::Get().SetCursorMode( RubyCursorMode::Locked );
	}

	static void EnableMouse()
	{
		Input::Get().SetCursorMode( RubyCursorMode::Normal );
	}

	static float SmoothingAlpha( bool enabled, float rate, float dt )
	{
		if( !enabled || rate <= 0.0f )
			return 1.0f;

		return 1.0f - glm::exp( -rate * dt );
	}

	void EditorCamera::OnUpdate( const Timestep ts )
	{
		// Clamp so a long hitch (e.g. a breakpoint) 
		// will not fling the camera.
		const float dt = glm::clamp( ts.Seconds(), 0.0f, 0.1f );

		const glm::vec2& mouse = Input::Get().MousePosition();
		const glm::vec2 mouseDelta = ( mouse - m_InitialMousePosition ) * 0.002f;

		m_InitialMousePosition = mouse;

		const bool flying = m_IsActive && Input::Get().MouseButtonPressed( RubyMouseButton_Right );

		glm::vec3 targetVelocity( 0.0f );

		if( flying )
		{
			m_CameraMode = CameraMode::Flycam;
			DisableMouse();

			const glm::vec3 worldUp = { 0.0f, 1.0f, 0.0f };
			const glm::vec3 forward = GetForwardDirection();
			const glm::vec3 right = glm::normalize( glm::cross( forward, worldUp ) );

			glm::vec3 direction( 0.0f );

			if( Input::Get().KeyPressed( RubyKey_Q ) ) direction -= worldUp;
			if( Input::Get().KeyPressed( RubyKey_E ) ) direction += worldUp;
			if( Input::Get().KeyPressed( RubyKey_S ) ) direction -= forward;
			if( Input::Get().KeyPressed( RubyKey_W ) ) direction += forward;
			if( Input::Get().KeyPressed( RubyKey_A ) ) direction -= right;
			if( Input::Get().KeyPressed( RubyKey_D ) ) direction += right;

			// Normalised so diagonals aren't faster.
			if( glm::dot( direction, direction ) > 0.0f )
				targetVelocity = glm::normalize( direction ) * GetCameraSpeed() * kFlySpeedScale;

			constexpr float kMaxMouseDelta = 0.12f;
			m_PendingYaw   += glm::clamp( mouseDelta.x, -kMaxMouseDelta, kMaxMouseDelta ) * kLookSensitivity;
			m_PendingPitch += glm::clamp( mouseDelta.y, -kMaxMouseDelta, kMaxMouseDelta ) * kLookSensitivity;
		}
		else
		{
			EnableMouse();
		}

		{
			const float alpha = SmoothingAlpha( m_SmoothingEnabled, m_MovementSmoothing, dt );
			m_PositionDelta = glm::mix( m_PositionDelta, targetVelocity, alpha );

			if( targetVelocity == glm::vec3( 0.0f ) && glm::dot( m_PositionDelta, m_PositionDelta ) < 1e-6f )
				m_PositionDelta = glm::vec3( 0.0f );
		}

		{
			const float alpha = SmoothingAlpha( m_SmoothingEnabled, m_RotationSmoothing, dt );

			const float yawStep = m_PendingYaw * alpha;
			const float pitchStep = m_PendingPitch * alpha;

			m_PendingYaw -= yawStep;
			m_PendingPitch -= pitchStep;

			if( glm::abs( m_PendingYaw ) < 1e-6f ) m_PendingYaw = 0.0f;
			if( glm::abs( m_PendingPitch ) < 1e-6f ) m_PendingPitch = 0.0f;

			m_Yaw += yawStep;
			m_Pitch += pitchStep;

			if( glm::abs( m_Pitch ) >= kMaxPitchRad )
			{
				m_Pitch = glm::clamp( m_Pitch, -kMaxPitchRad, kMaxPitchRad );
				m_PendingPitch = 0.0f;
			}
		}

		const glm::vec3 forward = GetForwardDirection();

		if( flying )
		{
			m_Position += m_PositionDelta * dt;
			m_FocalPoint = m_Position + forward * m_Distance;
			m_TargetDistance = m_Distance;
		}
		else
		{
			m_FocalPoint += m_PositionDelta * dt;

			if( m_CameraMode == CameraMode::Flycam )
			{
				m_Position += m_PositionDelta * dt;
				m_FocalPoint = m_Position + forward * m_Distance;
			}

			const float alpha = SmoothingAlpha( m_SmoothingEnabled, m_ZoomSmoothing, dt );
			m_Distance = glm::mix( m_Distance, m_TargetDistance, alpha );

			if( glm::abs( m_Distance - m_TargetDistance ) < 1e-4f * glm::max( 1.0f, m_TargetDistance ) )
				m_Distance = m_TargetDistance;

			m_Position = CalculatePosition();
		}

		UpdateCameraView();
	}

	float EditorCamera::GetCameraSpeed() const
	{
		float speed = m_NormalSpeed;
		if( Input::Get().KeyPressed( RubyKey_LeftCtrl ) )
			speed /= 2 - glm::log( m_NormalSpeed );
		if( Input::Get().KeyPressed( RubyKey_LeftShift ) )
			speed *= 2 - glm::log( m_NormalSpeed );

		return glm::clamp( speed, kMinSpeed, kMaxSpeed );
	}

	void EditorCamera::UpdateCameraView()
	{
		// NB: Pitch is clamped at 89 degrees,
		// so world up is always a valid up vector.
		const glm::vec3 worldUp = { 0.0f, 1.0f, 0.0f };
		const glm::vec3 forward = GetForwardDirection();

		m_Rotation = forward;
		m_RightDirection = glm::normalize( glm::cross( forward, worldUp ) );
		m_ViewMatrix = glm::lookAt( m_Position, m_Position + forward, worldUp );

		UpdateFrustum( ViewProjection() );
	}

	void EditorCamera::SetPosition( const glm::vec3& rPosition )
	{
		m_Position = rPosition;

		// Keep the focal point in front of the new position and 
		// drop any motion in progress, otherwise the next update 
		// would pull the camera back.
		m_FocalPoint = m_Position + GetForwardDirection() * m_Distance;
		m_TargetDistance = m_Distance;
		m_PositionDelta = glm::vec3( 0.0f );
	}

	void EditorCamera::Focus( const glm::vec3& focusPoint )
	{
		m_FocalPoint = focusPoint;
		m_CameraMode = CameraMode::Flycam;

		if( m_Distance > m_MinFocusDistance )
			m_Distance = m_MinFocusDistance;

		// Just fucking jump straight there right now!
		m_TargetDistance = m_Distance;
		m_PositionDelta = glm::vec3( 0.0f );
		m_PendingYaw = 0.0f;
		m_PendingPitch = 0.0f;

		m_Position = CalculatePosition();
		UpdateCameraView();
	}

	std::pair<float, float> EditorCamera::PanSpeed() const
	{
		const float x = glm::min( float( m_ViewportWidth ) / 1000.0f, 2.4f ); // max = 2.4f
		const float xFactor = 0.0366f * ( x * x ) - 0.1778f * x + 0.3021f;

		const float y = glm::min( float( m_ViewportHeight ) / 1000.0f, 2.4f ); // max = 2.4f
		const float yFactor = 0.0366f * ( y * y ) - 0.1778f * y + 0.3021f;

		return { xFactor, yFactor };
	}

	float EditorCamera::RotationSpeed() const
	{
		return 0.8f;
	}

	float EditorCamera::ZoomSpeed() const
	{
		return glm::clamp( m_TargetDistance * 0.15f, 0.25f, 500.0f );
	}

	void EditorCamera::OnEvent( Event& event )
	{
		if( event.Type == EventType::MouseScroll )
			OnMouseScroll( ( RubyMouseScrollEvent& ) event );
	}

	bool EditorCamera::OnMouseScroll( RubyMouseScrollEvent& e )
	{
		if( Input::Get().MouseButtonPressed( RubyMouseButton_Right ) )
		{
			// Scroll changes the fly speed when flying.
			m_NormalSpeed += e.GetOffsetY() * 0.3f * m_NormalSpeed;
			m_NormalSpeed = std::clamp( m_NormalSpeed, kMinSpeed, kMaxSpeed );
		}
		else
		{
			MouseZoom( e.GetOffsetY() );
		}

		return true;
	}

	void EditorCamera::MousePan( const glm::vec2& delta )
	{
		auto [xSpeed, ySpeed] = PanSpeed();
		m_FocalPoint -= GetRightDirection() * delta.x * xSpeed * m_Distance;
		m_FocalPoint += GetUpDirection() * delta.y * ySpeed * m_Distance;
	}

	void EditorCamera::MouseRotate( const glm::vec2& delta )
	{
		m_PendingYaw += delta.x * RotationSpeed();
		m_PendingPitch += delta.y * RotationSpeed();
	}

	void EditorCamera::MouseZoom( float notches )
	{
		// NB: Only moves the target, 
		// OnUpdate will eases the camera towards it.
		m_TargetDistance -= notches * ZoomSpeed();

		if( m_TargetDistance < kMinZoomDistance )
		{
			const float overshoot = kMinZoomDistance - m_TargetDistance;

			m_FocalPoint += GetForwardDirection() * overshoot;
			m_Distance += overshoot;
			m_TargetDistance = kMinZoomDistance;
		}
	}

	glm::vec3 EditorCamera::CalculatePosition() const
	{
		return m_FocalPoint - GetForwardDirection() * m_Distance;
	}
}

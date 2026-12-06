/********************************************************************************************
*                                                                                           *
*                                                                                           *
*                                                                                           *
* MIT License                                                                               *
*                                                                                           *
* Copyright (c) 2020 - 2026 BEAST                                                           *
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
#include "RubyCocoaBackend.h"

#include "Saturn/Core/Ruby/RubyWindow.h"

#include "Saturn/Vulkan/Texture.h"

#if defined( SAT_RBY_INCLUDE_VULKAN )
#include <vulkan_metal.h>
#endif

#import <Cocoa/Cocoa.h>
#import <QuartzCore/QuartzCore.h>
#import "RubyNSApp.h"

@interface NSCursor()
+ ( id ) _windowResizeNorthWestSouthEastCursor;
+ ( id ) _windowResizeNorthEastSouthWestCursor;
@end

@interface RubyMacWindow : NSWindow {}
@end

@implementation RubyMacWindow

- ( BOOL ) canBecomeKeyWindow
{
	// Required for NSWindowStyleMaskBorderless windows
	return YES;
}

- ( BOOL ) canBecomeMainWindow
{
	return YES;
}

@end

@interface RubyWindowNotificationMgr : NSObject< NSWindowDelegate >
{
	Saturn::RubyCocoaBackend* pThis;
}

- ( instancetype ) initForRuby:( Saturn::RubyCocoaBackend* )pBackend;
- ( void ) detachFromRuby;

@end

@interface RubyEventResponder : NSView< NSTextInputClient >
{
	Saturn::RubyCocoaBackend* pThis;
	NSTrackingArea* m_pTrackingArea;

	// Borderless window only...
	NSButton* m_pCloseButton;
	NSButton* m_pMinimiseButton;
	NSButton* m_pMaximiseButton;
	BOOL m_MouseInStandardButtons;
	BOOL m_MovingWindow;
	NSTimeInterval m_LastTitlebarClickTime;
	NSPoint m_LastTitlebarClickLocation;
}

- ( instancetype ) initForRuby:( Saturn::RubyCocoaBackend* )initEventResponder;
- ( void )postInit;
- ( void ) detachFromRuby;
- ( void ) redrawStandardButtons;

@end

namespace Saturn {
	struct RubyMacOSData
	{
		RubyMacWindow* m_pWindow = nil;
		RubyEventResponder* m_pView = nil;
		RubyWindowNotificationMgr* m_pNotificationMgr = nil;
	   
		// May be null, only valid when the user has
		// set the cursor to a custom image OR
		// the cursor is locked and hidden.
		NSCursor* m_pCursor = nil;
		CAMetalLayer* m_pMetalLayer = nil;

		~RubyMacOSData() 
		{
		}
	};
}

@implementation RubyEventResponder

- ( instancetype ) initForRuby:( Saturn::RubyCocoaBackend* ) initEventResponder
{
	self = [ super init ];
	if (self != nil)
	{
		pThis = initEventResponder;
		m_pTrackingArea = nil;

		[ self updateTrackingAreas ];
		[ self registerForDraggedTypes:@[ NSPasteboardTypeURL ] ];

		if( pThis->GetParent()->GetStyle() == Saturn::RubyStyle::Borderless )
		{
			NSWindowStyleMask buttonStyle =
				NSWindowStyleMaskTitled |
				NSWindowStyleMaskClosable |
				NSWindowStyleMaskMiniaturizable |
				NSWindowStyleMaskResizable;

			// Thank You: https://github.com/Geno-IDE/Geno/blob/master/src/Geno/C%2B%2B/GUI/Platform/macOS/macOSContentView.mm
			// We use retain here so the release in dealloc is balanced.
			m_pCloseButton       = [ [ NSWindow standardWindowButton:NSWindowCloseButton       forStyleMask:buttonStyle ] retain ];
			m_pMinimiseButton    = [ [ NSWindow standardWindowButton:NSWindowMiniaturizeButton forStyleMask:buttonStyle ] retain ];
			m_pMaximiseButton    = [ [ NSWindow standardWindowButton:NSWindowZoomButton        forStyleMask:buttonStyle ] retain ];
		}
	}

	return self;
}

- (void)postInit
{
	// Only borderless windows have custom standard buttons.
	if( m_pCloseButton == nil )
		return;

	CGFloat y = self.bounds.size.height - 22.0f;
	[ m_pCloseButton       setFrameOrigin:{  7.0f, y } ];
	[ m_pMinimiseButton    setFrameOrigin:{ 27.0f, y } ];
	[ m_pMaximiseButton    setFrameOrigin:{ 47.0f, y } ];

	[ m_pCloseButton       setAutoresizingMask:NSViewMinYMargin ];
	[ m_pMinimiseButton    setAutoresizingMask:NSViewMinYMargin ];
	[ m_pMaximiseButton    setAutoresizingMask:NSViewMinYMargin ];

	[ self addSubview:m_pCloseButton    ];
	[ self addSubview:m_pMinimiseButton ];
	[ self addSubview:m_pMaximiseButton ];
}

// Apple can keep this view (and its window) alive and keep sending it
// events after the backend has been deleted so this is why we have
// to do this.
- ( void ) detachFromRuby
{
	pThis = nullptr;

	// Remove tracking area.
	[ self updateTrackingAreas ];
}

- ( void ) redrawStandardButtons
{
	m_pCloseButton.needsDisplay    = YES;
	m_pMinimiseButton.needsDisplay = YES;
	m_pMaximiseButton.needsDisplay = YES;
}

- ( BOOL )_mouseInGroup:( NSButton* ) pButton
{
	return m_MouseInStandardButtons;
}

- ( void ) dealloc
{
	[ m_pCloseButton release ];
	[ m_pMinimiseButton release ];
	[ m_pMaximiseButton release ];

	m_pCloseButton = nil;
	m_pMinimiseButton = nil;
	m_pMaximiseButton = nil;

	pThis = nil;
	[m_pTrackingArea release];
	[super dealloc];
}

-( BOOL ) isOpaque
{
	return [ [ self window ] isOpaque ];
}

-( BOOL ) canBecomeKeyView
{
	return YES;
}

-( BOOL ) wantsUpdateLayer
{
	return YES;
}

- ( BOOL ) acceptsFirstResponder
{
	return YES;
}

- ( BOOL ) becomeFirstResponder
{
	return YES;
}

-( void ) updateTrackingAreas
{
	// Thanks GLFW: https://github.com/glfw/glfw/blob/92dcf4ce74f2e2554a98fea09be7c705c17daa5a/src/cocoa_window.m#L539
	if( m_pTrackingArea != nil )
	{
		[ self removeTrackingArea:m_pTrackingArea ];
		[ m_pTrackingArea release ];
		m_pTrackingArea = nil;
	}

	// Detached from the backend,
    // so we dont fire events.
	if( pThis == nullptr )
	{
		[ super updateTrackingAreas ];
		return;
	}

	const NSTrackingAreaOptions options = NSTrackingMouseEnteredAndExited | 
											NSTrackingActiveInKeyWindow |
											NSTrackingEnabledDuringMouseDrag |
											NSTrackingCursorUpdate |
											NSTrackingInVisibleRect |
											NSTrackingAssumeInside;

	m_pTrackingArea = [ [ NSTrackingArea alloc ] initWithRect:[ self bounds ]
												   options:options
													 owner:self
												  userInfo:nil ];

	[ self addTrackingArea:m_pTrackingArea ];
	[ super updateTrackingAreas ];
}

- ( void ) updateButtons:( NSEvent* ) pEvent 
{
	if( pThis == nullptr || pThis->GetParent()->GetStyle() != Saturn::RubyStyle::Borderless )
		return;

	const NSPoint location = [ pEvent locationInWindow ];
	const NSRect windowRect = [ self frame ];

	m_MouseInStandardButtons = location.y > ( windowRect.size.height - pThis->GetParent()->GetTitlebarHeight() ) && location.x < 67.0f;
	m_pCloseButton.needsDisplay    = YES;
	m_pMinimiseButton.needsDisplay = YES;
	m_pMaximiseButton.needsDisplay = YES;
}

- ( void ) mouseMoved:( NSEvent* ) event
{
	if( pThis == nullptr || m_MovingWindow )
		return;

	const NSPoint position = [ event locationInWindow ];
	const NSRect contentRect = [ pThis->GetData()->m_pView frame ];

	if( pThis->GetParent()->GetCursorMode() == Saturn::RubyCursorMode::Locked )
	{
		const auto deltaPos = pThis->GetLockedMouseDelta();

		const Saturn::RubyIVec2 eventDeltaPos = { 
			( int )( [ event deltaX ] - deltaPos.x ), 
			( int )( [ event deltaY ] - deltaPos.y ) };
		
		auto deltaLocked = pThis->GetParent()->GetVirtualMousePos();
		deltaLocked += eventDeltaPos;

		pThis->GetParent()->DispatchEvent< Saturn::RubyMouseMoveEvent >( 
			Saturn::EventType::MouseMoved, 
			( float ) deltaLocked.x,  
			( float ) deltaLocked.y );

		pThis->GetParent()->IntrnlSetLockedMousePos( deltaLocked );
	}
	else
	{
		pThis->GetParent()->DispatchEvent< Saturn::RubyMouseMoveEvent >( Saturn::EventType::MouseMoved, ( float ) position.x,  contentRect.size.height - ( float ) position.y );
	}

	pThis->SetLockedMouseDelta( 0.0f, 0.0f );

	pThis->GetParent()->IntrnlSetLastMousePos( { static_cast< int >( position.x ),  static_cast< int >( contentRect.size.height - position.y ) } );

	[ self updateButtons:event ];
}

- ( void ) mouseDragged:( NSEvent* ) event
{
	[ self mouseMoved:event ];
}

- ( void ) mouseDown:( NSEvent* ) event
{
	if( pThis == nullptr )
		return;

	if( pThis->GetParent()->GetStyle() == Saturn::RubyStyle::Borderless )
	{
		const NSPoint location = [ event locationInWindow ];
		const NSRect windowRect = [ self frame ];

		// Check if we are over the titlebar... if we are we then we have 2 cases.
		// (1): we should drag is the mouse has been down for a long enough time.
		// (2): we should maximise if we have been double clicked.
		if( !pThis->GetParent()->GetTitlebarCond() && ( location.y > ( windowRect.size.height - pThis->GetParent()->GetTitlebarHeight() ) ) ) 
		{
			const NSPoint mouseScreenPos = [ NSEvent mouseLocation ];
			const NSTimeInterval interval = [ event timestamp ];

			// Outcome (2)... check for double click
			if( ( interval - m_LastTitlebarClickTime ) < 1.0 && NSEqualPoints( mouseScreenPos, m_LastTitlebarClickLocation ) ) 
			{
				pThis->GetParent()->Maximize();

				m_MovingWindow = NO;
				m_LastTitlebarClickTime = 0;
				m_LastTitlebarClickLocation = { 0.0f, 0.0f };
			}
			else
			{
				// Outcome (1)...
				m_MovingWindow = true;
				m_LastTitlebarClickTime = interval;
				m_LastTitlebarClickLocation = mouseScreenPos;

				// Call native event.
				[ self.window performWindowDragWithEvent:event ];
			}
		}
		else
		{
			m_MovingWindow = NO;
		}
	}

	pThis->GetParent()->IntrnlSetMouseState( Saturn::RubyMouseButton_Left, true );
	pThis->GetParent()->DispatchEvent< Saturn::RubyMouseEvent >( Saturn::EventType::MousePressed, ( int ) Saturn::RubyMouseButton_Left );
}

- ( void ) mouseUp:( NSEvent* )event
{
	if( pThis == nullptr )
		return;

	if( m_MovingWindow )
	{
		m_MovingWindow = NO;
	}

	pThis->GetParent()->IntrnlSetMouseState( Saturn::RubyMouseButton_Left, false );
	pThis->GetParent()->DispatchEvent< Saturn::RubyMouseEvent >( Saturn::EventType::MouseReleased, ( int ) Saturn::RubyMouseButton_Left );
}

- ( void ) rightMouseDragged:( NSEvent* ) event
{
	[ self mouseMoved:event ];
}

- ( void ) rightMouseDown:( NSEvent* ) event
{
	if( pThis == nullptr )
		return;

	pThis->GetParent()->IntrnlSetMouseState( Saturn::RubyMouseButton_Right, true );
	pThis->GetParent()->DispatchEvent< Saturn::RubyMouseEvent >( Saturn::EventType::MousePressed, ( int ) Saturn::RubyMouseButton_Right );
}

- ( void ) rightMouseUp:( NSEvent* ) event
{
	if( pThis == nullptr )
		return;

	pThis->GetParent()->IntrnlSetMouseState( Saturn::RubyMouseButton_Right, false );
	pThis->GetParent()->DispatchEvent< Saturn::RubyMouseEvent >( Saturn::EventType::MouseReleased, ( int )Saturn::RubyMouseButton_Right );
}

static Saturn::RubyMouseButton RubyOtherMouseButton( NSInteger buttonNumber )
{
	switch( buttonNumber )
	{
		case 2:  return Saturn::RubyMouseButton_Middle;
		case 3:  return Saturn::RubyMouseButton_Extra1;
		case 4:  return Saturn::RubyMouseButton_Extra2;
		default: return Saturn::RubyMouseButton_Unknown;
	}
}

- ( void ) otherMouseDragged:( NSEvent* ) event
{
	[ self mouseMoved:event ];
}

- ( void ) otherMouseDown:( NSEvent* ) event
{
	const Saturn::RubyMouseButton button = RubyOtherMouseButton( [ event buttonNumber ] );
	if( pThis == nullptr || button == Saturn::RubyMouseButton_Unknown )
		return;

	pThis->GetParent()->IntrnlSetMouseState( button, true );
	pThis->GetParent()->DispatchEvent< Saturn::RubyMouseEvent >( Saturn::EventType::MousePressed, ( int ) button );
}

- ( void ) otherMouseUp:( NSEvent* ) event
{
	const Saturn::RubyMouseButton button = RubyOtherMouseButton( [ event buttonNumber ] );
	if( pThis == nullptr || button == Saturn::RubyMouseButton_Unknown )
		return;

	pThis->GetParent()->IntrnlSetMouseState( button, false );
	pThis->GetParent()->DispatchEvent< Saturn::RubyMouseEvent >( Saturn::EventType::MouseReleased, ( int ) button );
}

- ( void ) mouseEntered:( NSEvent* ) event
{
	if( pThis == nullptr )
		return;

	pThis->GetParent()->DispatchEvent< Saturn::Event >( Saturn::EventType::MouseEnterWindow, Saturn::EventCategory::EC_Ruby );
}

- ( void ) mouseExited:( NSEvent* )event
{
	if( pThis == nullptr )
		return;

	if( pThis->GetParent()->GetCursorMode() == Saturn::RubyCursorMode::Locked )
	{
		pThis->SetMouseCursor( Saturn::RubyCursorType::Arrow );
	}

	pThis->GetParent()->DispatchEvent<Saturn::Event>( Saturn::EventType::MouseLeaveWindow, Saturn::EventCategory::EC_Ruby );
}

- (void)scrollWheel:(NSEvent*)event
{
	if( pThis == nullptr )
		return;

	float xOffset = [ event scrollingDeltaX ];
	float yOffset = [ event scrollingDeltaY ];

	if( [event hasPreciseScrollingDeltas] )
	{
		xOffset *= 0.1f;
		yOffset *= 0.1f;
	}

	if( xOffset != 0.0f || yOffset != 0.0f )
	{
		pThis->GetParent()->DispatchEvent<Saturn::RubyMouseScrollEvent>( Saturn::EventType::MouseScroll, xOffset, yOffset );
	}
}

static int TranslateMacOSModifiers( NSUInteger flags ) 
{
	int mods = Saturn::RubyKey_UnknownKey;

	if( flags & NSEventModifierFlagShift )
		mods |= Saturn::RubyKey_LeftShift;

	if( flags & NSEventModifierFlagCommand )
		mods |= Saturn::RubyKey_OSKey;

	if( flags & NSEventModifierFlagOption )
		mods |= Saturn::RubyKey_LeftAlt;

	if( flags & NSEventModifierFlagControl )
		mods |= Saturn::RubyKey_LeftCtrl;

	if( flags & NSEventModifierFlagCapsLock )
		mods |= Saturn::RubyKey_CapsLock;

	return mods;
}

static Saturn::RubyKey ConvertMacOSVkToRuby( uint16_t vk ) 
{
	using namespace Saturn;

	switch( vk )
	{
		default:
		{
			const std::string hex = std::format( "{:08X}", vk );
			SAT_CORE_WARN( "[Ruby] Unknown Key!, Cocoa scan code: CSC/0x{}", hex );
			return RubyKey_UnknownKey;
		}

		case 0x0: return RubyKey_A;
		case 0xB: return RubyKey_B;
		case 0x8: return RubyKey_C;
		case 0x2: return RubyKey_D;
		case 0xE: return RubyKey_E;
		case 0x3: return RubyKey_F;
		case 0x5: return RubyKey_G;
		case 0x4: return RubyKey_H;
		case 0x22: return RubyKey_I;
		case 0x26: return RubyKey_J;
		case 0x28: return RubyKey_K;
		case 0x25: return RubyKey_L;
		case 0x2E: return RubyKey_M;
		case 0x2D: return RubyKey_N;
		case 0x1F: return RubyKey_O;
		case 0x23: return RubyKey_P;
		case 0x0C: return RubyKey_Q;
		case 0x0F: return RubyKey_R;
		case 0x01: return RubyKey_S;
		case 0x11: return RubyKey_T;
		case 0x20: return RubyKey_U;
		case 0x09: return RubyKey_V;
		case 0x0D: return RubyKey_W;
		case 0x07: return RubyKey_X;
		case 0x10: return RubyKey_Y;
		case 0x06: return RubyKey_Z;

		case 0x12: return RubyKey_Num1;
		case 0x13: return RubyKey_Num2;
		case 0x14: return RubyKey_Num3;
		case 0x15: return RubyKey_Num4;
		case 0x17: return RubyKey_Num5;
		case 0x16: return RubyKey_Num6;
		case 0x1A: return RubyKey_Num7;
		case 0x1C: return RubyKey_Num8;
		case 0x19: return RubyKey_Num9;
		case 0x1D: return RubyKey_Num0;

		case 0x33: return RubyKey_Backspace;
		case 0x37: return RubyKey_OSKey;
		case 0x38: return RubyKey_LeftShift;
		case 0x30: return RubyKey_Tab;
		case 0x24: return RubyKey_Enter;
		case 0x31: return RubyKey_Space;

        case 0x35: return RubyKey_Esc;
        case 0x36: return RubyKey_OSKeyRight;

		case 0x7B: return RubyKey_LeftArrow;
		case 0x7C: return RubyKey_RightArrow;
		case 0x7E: return RubyKey_UpArrow;
		case 0x7D: return RubyKey_DownArrow;

		case 0x7A: return RubyKey_F1;
		case 0x78: return RubyKey_F2;
		case 0x63: return RubyKey_F3;
		case 0x76: return RubyKey_F4;
		case 0x60: return RubyKey_F5;
		case 0x61: return RubyKey_F6;
		case 0x62: return RubyKey_F7;
		case 0x64: return RubyKey_F8;
		case 0x65: return RubyKey_F9;
		case 0x6D: return RubyKey_F10;
		case 0x67: return RubyKey_F11;
		case 0x6F: return RubyKey_F12;

		case 0x39: return RubyKey_CapsLock;
		case 0x3C: return RubyKey_RightShift;
		case 0x3B: return RubyKey_LeftCtrl;
		case 0x3E: return RubyKey_RightCtrl;
		case 0x3A: return RubyKey_LeftAlt;
		case 0x3D: return RubyKey_RightAlt;
		case 0x3F: return RubyKey_UnknownKey;

		case 0x72: return RubyKey_Insert;
		case 0x75: return RubyKey_Delete;
		case 0x73: return RubyKey_Home;
		case 0x77: return RubyKey_End;
		case 0x74: return RubyKey_PageUp;
		case 0x79: return RubyKey_PageDown;

		case 0x29: return RubyKey_Semicolon;
		case 0x27: return RubyKey_Apostrophe;
		case 0x2A: return RubyKey_Backslash;
		case 0x1B: return RubyKey_Minus;
		case 0x18: return RubyKey_Equal;
		case 0x1E: return RubyKey_RightBracket;
		case 0x21: return RubyKey_LeftBracket;
		case 0x2B: return RubyKey_Comma;
		case 0x2C: return RubyKey_Slash;
		case 0x2F: return RubyKey_Period;
		case 0x32: return RubyKey_Grave;
		case 0x0A: return RubyKey_Grave;

		case 0x47: return RubyKey_NumLock;
		case 0x52: return RubyKey_Numpad0;
		case 0x53: return RubyKey_Numpad1;
		case 0x54: return RubyKey_Numpad2;
		case 0x55: return RubyKey_Numpad3;
		case 0x56: return RubyKey_Numpad4;
		case 0x57: return RubyKey_Numpad5;
		case 0x58: return RubyKey_Numpad6;
		case 0x59: return RubyKey_Numpad7;
		case 0x5B: return RubyKey_Numpad8;
		case 0x5C: return RubyKey_Numpad9;
		case 0x41: return RubyKey_NumpadDecimal;
		case 0x43: return RubyKey_NumpadMultiply;
		case 0x45: return RubyKey_NumpadAdd;
		case 0x4B: return RubyKey_NumpadDivide;
		case 0x4C: return RubyKey_NumpadEnter;
		case 0x4E: return RubyKey_NumpadSubtract;
   }
}

static NSUInteger RubyModifierKeyToNS( Saturn::RubyKey key )
{
	switch( key )
	{
		default: return 0u;

		case Saturn::RubyKey_LeftCtrl:
		case Saturn::RubyKey_RightCtrl:
		{
			return NSEventModifierFlagControl;
		}

		case Saturn::RubyKey_LeftShift:
		case Saturn::RubyKey_RightShift:
		{
			return NSEventModifierFlagShift;
		}

		case Saturn::RubyKey_LeftAlt:
		case Saturn::RubyKey_RightAlt:
		{
			return NSEventModifierFlagOption;
		}

        case Saturn::RubyKey_OSKeyRight:
		case Saturn::RubyKey_OSKey:
		{
			return NSEventModifierFlagCommand;
		}

		case Saturn::RubyKey_CapsLock:
		{
			return NSEventModifierFlagCapsLock;
		}
   }
}

- ( void )flagsChanged:( NSEvent * )event
{
	if( pThis == nullptr )
		return;

	const Saturn::RubyKey saturnKey = ConvertMacOSVkToRuby( [ event keyCode ] );
	const int Modifiers = TranslateMacOSModifiers( [ event modifierFlags ] );
	const uint32_t modifierFlags = [ event modifierFlags ] & NSEventModifierFlagDeviceIndependentFlagsMask;
	const auto NSEventFlag = RubyModifierKeyToNS( saturnKey );

	if( NSEventFlag & modifierFlags ) 
	{
		if( Saturn::RubyLibrary::Get().IsKeyDown( saturnKey ) )
		{
			pThis->GetParent()->IntrnlSetKeyDown( saturnKey, false );
			pThis->GetParent()->DispatchEvent<Saturn::RubyKeyEvent>( Saturn::EventType::KeyReleased, saturnKey, [ event keyCode ], Modifiers );
		}
		else 
		{
			pThis->GetParent()->IntrnlSetKeyDown( saturnKey, true );
			pThis->GetParent()->DispatchEvent<Saturn::RubyKeyEvent>( Saturn::EventType::KeyPressed, saturnKey, [ event keyCode ], Modifiers );
		}
	}
	else
	{
		pThis->GetParent()->IntrnlSetKeyDown( saturnKey, false );
		pThis->GetParent()->DispatchEvent<Saturn::RubyKeyEvent>( Saturn::EventType::KeyReleased, saturnKey, [ event keyCode ], Modifiers );
	}

	[ self updateButtons:event ];
}

- ( void ) keyDown:( NSEvent* ) event 
{
	if( pThis == nullptr )
		return;

	const Saturn::RubyKey saturnKey = ConvertMacOSVkToRuby( [ event keyCode ] );
	const int Modifiers = TranslateMacOSModifiers( [ event modifierFlags ] );

	pThis->GetParent()->IntrnlSetKeyDown( saturnKey, true );
	pThis->GetParent()->DispatchEvent<Saturn::RubyKeyEvent>( Saturn::EventType::KeyPressed, saturnKey, [ event keyCode ], Modifiers );

	[self interpretKeyEvents:@[event]];
}

- ( void ) keyUp:( NSEvent* ) event 
{
	if( pThis == nullptr )
		return;

	const Saturn::RubyKey saturnKey = ConvertMacOSVkToRuby( [ event keyCode ] );
	const int Modifiers = TranslateMacOSModifiers( [ event modifierFlags ] );

	pThis->GetParent()->IntrnlSetKeyDown( saturnKey, false );
	pThis->GetParent()->DispatchEvent<Saturn::RubyKeyEvent>( Saturn::EventType::KeyReleased, saturnKey, [ event keyCode ], Modifiers );
}

- ( void ) insertText:( id ) aString replacementRange:( NSRange ) replacementRange
{
	if( pThis == nullptr )
		return;

	NSString* pCharacters;
	if( [ aString isKindOfClass:[ NSAttributedString class ] ] )
		pCharacters = [ aString string ];
	else
		pCharacters = ( NSString* ) aString;

	for( NSUInteger i = 0; i < [pCharacters length]; ++i )
	{
		uint16_t wc = [ pCharacters characterAtIndex:i ];
		pThis->GetParent()->DispatchEvent<Saturn::RubyCharacterEvent>( Saturn::EventType::InputCharacter, wc );
	}
}

- ( void ) doCommandBySelector:( SEL) selector
{
}


- ( BOOL ) hasMarkedText
{
	return NO;
}

- ( NSRange ) markedRange
{
	return NSMakeRange( NSNotFound, 0 );
}

- ( NSRange ) selectedRange
{
	return NSMakeRange( NSNotFound, 0 );
}

- ( void ) setMarkedText:( nonnull id )string selectedRange:( NSRange )selectedRange replacementRange:( NSRange )replacementRange
{
}

- ( void ) unmarkText
{
}

- ( NSAttributedString* )attributedSubstringForProposedRange:( NSRange ) range 
					   actualRange:( NSRangePointer ) actualRange
{
	return nil;
}

- ( NSUInteger )characterIndexForPoint:( NSPoint ) point
{
	return 0;
}

- ( NSRect ) firstRectForCharacterRange:( NSRange ) range
						 actualRange:( NSRangePointer ) actualRange
{
	const NSRect frame = [ self frame ];
	return NSMakeRect( frame.origin.x, frame.origin.y, 0.0, 0.0 );
}

- ( NSArray< NSAttributedStringKey >* ) validAttributesForMarkedText
{
	return @[];
}

@end

@implementation RubyWindowNotificationMgr

- ( instancetype ) initForRuby:( Saturn::RubyCocoaBackend* )pBackend
{
	self = [ super init ];
	if (self != nil)
		pThis = pBackend;

	return self;
}

- ( void ) detachFromRuby
{
	pThis = nullptr;
}

- ( BOOL ) windowShouldClose:( id )sender
{
	if( pThis == nullptr )
		return NO;

	pThis->GetParent()->DispatchEvent<Saturn::Event>( Saturn::EventType::Close, Saturn::EventCategory::EC_Ruby );
	pThis->CloseWindow();

	return NO;
}

- ( void ) windowDidBecomeKey:( NSNotification* )notification
{
	if( pThis == nullptr )
		return;

	pThis->GetParent()->DispatchEvent<Saturn::RubyFocusEvent>( Saturn::EventType::WindowFocus, true );

	[ pThis->GetData()->m_pView redrawStandardButtons ];
}

- ( void ) windowDidResignKey:( NSNotification* )notification
{
	if( pThis == nullptr )
		return;

	pThis->GetParent()->DispatchEvent<Saturn::RubyFocusEvent>( Saturn::EventType::WindowFocus, false );

	[ pThis->GetData()->m_pView redrawStandardButtons ];
}

- ( void ) windowDidResize:( NSNotification* )notification
{
	if( pThis == nullptr )
		return;

	const NSRect contentRect = [ pThis->GetData()->m_pView frame ];
	const NSRect framebufferRect = [ pThis->GetData()->m_pView convertRectToBacking:contentRect ];

	pThis->GetParent()->DispatchEvent<Saturn::RubyWindowResizeEvent>( Saturn::EventType::Resize, static_cast< uint32_t >( framebufferRect.size.width ), static_cast< uint32_t >( framebufferRect.size.height ) );
}

- ( void ) windowDidChangeBackingProperties:( NSNotification* )notification
{
	if( pThis == nullptr )
		return;

	// The window moved to a display with a different scale (e.g. retina to non-Retina).
    // The swapchain is sized from the Metal layer,
    // so update the layer and send a resize with the new pixel size.
	Saturn::RubyMacOSData* pData = pThis->GetData();
	const CGFloat scale = [ pData->m_pWindow backingScaleFactor ];

	if( [ pData->m_pMetalLayer contentsScale ] == scale )
		return;

	[ pData->m_pMetalLayer setContentsScale:scale ];

	const NSRect framebufferRect = [ pData->m_pView convertRectToBacking:[ pData->m_pView bounds ] ];
	pThis->GetParent()->DispatchEvent<Saturn::RubyWindowResizeEvent>( Saturn::EventType::Resize, static_cast< uint32_t >( framebufferRect.size.width ), static_cast< uint32_t >( framebufferRect.size.height ) );
}

- (void) windowDidEnterFullScreen:( NSNotification* ) notification
{
}

@end

// Stolen from GLFW.
static float RubyTransformYCocoa( float y )
{
	return CGDisplayBounds( CGMainDisplayID() ).size.height - y - 1;
}

static bool s_CursorHidden = false;

static void RubyHideCursor()
{
	if( !s_CursorHidden )
	{
		[ NSCursor hide ];
		s_CursorHidden = true;
	}
}

static void RubyShowCursor()
{
	if( s_CursorHidden )
	{
		[ NSCursor unhide ];
		s_CursorHidden = false;
	}
}

// Returns an autoreleased NSString, please make sure to call this
// in an @autoreleasepool!
static NSString* RubyWideToNSString( std::wstring_view rString )
{
	return [ [ [ NSString alloc ] initWithBytes:rString.data()
										  length:rString.size() * sizeof( wchar_t )
										encoding:NSUTF32LittleEndianStringEncoding ] autorelease ];
}

namespace Saturn {

	RubyCocoaBackend::RubyCocoaBackend( const RubyWindowSpecification& rSpec, RubyWindow* pWindow )
	{
		m_WindowSpecification = rSpec;
		m_pWindow = pWindow;
		m_pData = new RubyMacOSData();
	}

	static NSWindowStyleMask ChooseStyle( RubyStyle rubyStyle ) 
	{
		switch( rubyStyle )
		{
			default:
			case RubyStyle::Default:
			{
				return NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable;   
			};

			case RubyStyle::Borderless:
			{
				return NSWindowStyleMaskBorderless | NSWindowStyleMaskResizable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskClosable;
			};

			case RubyStyle::BorderlessFullscreen:
			{
				// NSWindowStyleMaskResizable must be here,
				// otherwise the window will not be able to enter fullscreen.
				return NSWindowStyleMaskBorderless | NSWindowStyleMaskResizable;
			};

			case RubyStyle::BorderlessNoResize:
			{
				return NSWindowStyleMaskBorderless;
			};
		}
	}

	void RubyCocoaBackend::Create()
	{
		@autoreleasepool
		{
			NSRect frame = NSMakeRect( 0, 0, m_WindowSpecification.Width, m_WindowSpecification.Height );
			const auto style = ChooseStyle( m_WindowSpecification.Style );

			m_pData->m_pNotificationMgr = [ [ RubyWindowNotificationMgr alloc ] initForRuby:this ];

			m_pData->m_pWindow =
				[ [ RubyMacWindow alloc ]
					initWithContentRect:frame
					styleMask:style
					backing:NSBackingStoreBuffered
					defer:NO ];

			// This means we must call release ourselves!
			[ m_pData->m_pWindow setReleasedWhenClosed:NO ];

			[ m_pData->m_pWindow setTitle:RubyWideToNSString( m_WindowSpecification.Name ) ];

			// Create the view.
			m_pData->m_pView = [ [ RubyEventResponder alloc ] initForRuby:this ];

			[ m_pData->m_pWindow setContentView:m_pData->m_pView ];
			[ m_pData->m_pWindow makeFirstResponder:m_pData->m_pView ];
			[ m_pData->m_pWindow setDelegate:m_pData->m_pNotificationMgr ];
			[ m_pData->m_pWindow setAcceptsMouseMovedEvents:YES ];
			[ m_pData->m_pWindow setRestorable:NO ];

			// NB: We own this layer.
			m_pData->m_pMetalLayer = [ [ CAMetalLayer alloc ] init ];
			[ m_pData->m_pView setWantsLayer:YES ];
			[ m_pData->m_pView setLayer:m_pData->m_pMetalLayer ];

			[ m_pData->m_pMetalLayer setContentsScale:[ m_pData->m_pWindow backingScaleFactor ] ];

			[ m_pData->m_pView postInit ];

			if( m_WindowSpecification.Style == RubyStyle::BorderlessFullscreen )
			{
				// Centre the window so that leaving fullscreen doesn't leave it stuck in the bottom-left corner.
				[ m_pData->m_pWindow center ];

				PresentWindow( RubyWindowShowCmd::Fullscreen );
			}
			else if( m_WindowSpecification.ShowNow )
				PresentWindow();
		}
	}

	RubyCocoaBackend::~RubyCocoaBackend()
	{
		SAT_CORE_ASSERT( m_pData == nullptr, "DestroyWindow() must be called before destroying the backend!" );
	}

	void RubyCocoaBackend::PollEvents()
	{
		@autoreleasepool 
		{
			while(true) 
			{
				NSEvent* pEvent = [ NSApp nextEventMatchingMask:NSEventMaskAny
										untilDate:[ NSDate distantPast ]
										inMode:NSDefaultRunLoopMode
										dequeue:YES ];

				if( pEvent == nil )
					break;

				[ NSApp sendEvent:pEvent ];
			}
		}
	}

	void RubyCocoaBackend::Maximize()
	{
		if( ![ m_pData->m_pWindow isZoomed ] )
			[ m_pData->m_pWindow zoom:nil ];
	}

	void RubyCocoaBackend::Minimize()
	{
		if( ![ m_pData->m_pWindow isMiniaturized ] )
			[ m_pData->m_pWindow miniaturize:nil ];
	}

	void RubyCocoaBackend::Restore()
	{
		if( [ m_pData->m_pWindow isMiniaturized ] )
			[ m_pData->m_pWindow deminiaturize:nil ];
		else if( [ m_pData->m_pWindow isZoomed ] )
			[ m_pData->m_pWindow zoom:nil ];
	}

	bool RubyCocoaBackend::Minimized()
	{
		return [ m_pData->m_pWindow isMiniaturized ];
	}

	bool RubyCocoaBackend::Maximized()
	{
		return [ m_pData->m_pWindow isZoomed ];
	}

	bool RubyCocoaBackend::Focused()
	{
		return [ m_pData->m_pWindow isVisible ] && [ m_pData->m_pWindow isKeyWindow ];
	}

	WindowType RubyCocoaBackend::GetNativeHandle()
	{
		return ( WindowType ) m_pData->m_pWindow;
	}

	void RubyCocoaBackend::DestroyWindow()
	{
		@autoreleasepool
		{
			// The window and view may outlive us, so
            // we need to make sure that any events
            // cannot use us if we've already been
            // deleted.
			[ m_pData->m_pView detachFromRuby ];
			[ m_pData->m_pNotificationMgr detachFromRuby ];

			[ m_pData->m_pWindow orderOut:nil ];
			[ m_pData->m_pWindow setDelegate:nil ];

			// Clean up NS data.
			[ m_pData->m_pNotificationMgr release ];
			m_pData->m_pNotificationMgr = nil;

			[ m_pData->m_pView release ];
			m_pData->m_pView = nil;

			[ m_pData->m_pMetalLayer release ];
			m_pData->m_pMetalLayer = nil;

			// releasedWhenClosed is false, so we
            // _must_ call release!
			[ m_pData->m_pWindow close ];
			[ m_pData->m_pWindow release ];
			m_pData->m_pWindow = nil;

			// GLFW does this, so we will too.
			PollEvents();

			delete m_pData;
			m_pData = nullptr;
		}
	}

	void RubyCocoaBackend::CloseWindow()
	{
		[ m_pData->m_pWindow close ];
		m_WindowClosed = true;
	}

	void RubyCocoaBackend::PresentWindow( RubyWindowShowCmd Command /*= RubyWindowShowCmd::Default */ )
	{
		switch( Command ) 
		{
			case RubyWindowShowCmd::Default:
			{
				[ m_pData->m_pWindow makeKeyAndOrderFront:nil ];
			} break;

			case RubyWindowShowCmd::NoActivate:
			{
				[ m_pData->m_pWindow orderFront:nil ];
			} break;

			case RubyWindowShowCmd::Fullscreen:
			{
				// Per Apple's own documentation: 
				// https://developer.apple.com/library/archive/documentation/General/Conceptual/MOSXAppProgrammingGuide/FullScreenApp/FullScreenApp.html
				[ m_pData->m_pWindow setCollectionBehavior:[ m_pData->m_pWindow collectionBehavior ] | NSWindowCollectionBehaviorFullScreenPrimary ];

				[ m_pData->m_pWindow makeKeyAndOrderFront:nil ];

				if( !( [ m_pData->m_pWindow styleMask ] & NSWindowStyleMaskFullScreen ) )
					[ m_pData->m_pWindow toggleFullScreen:nil ];
			} break;
		}
	}

	void RubyCocoaBackend::HideWindow()
	{
		[ m_pData->m_pWindow orderOut:nil ];
	}

	void RubyCocoaBackend::ResizeWindow( uint32_t Width, uint32_t Height )
	{
		@autoreleasepool
		{
			NSRect contentRect = [ m_pData->m_pWindow contentRectForFrameRect:[ m_pData->m_pWindow frame ] ];

			// Cocoa's origin is bottom-left but we want to keep the top-left corner
            // where it is like the other platforms.
			contentRect.origin.y += contentRect.size.height - Height;
			contentRect.size = NSMakeSize( Width, Height );

			[ m_pData->m_pWindow setFrame:[ m_pData->m_pWindow frameRectForContentRect:contentRect ] display:YES animate:NO ];
		}
	}

	RubyIVec2 RubyCocoaBackend::GetSize() const
	{
		const NSRect contentRect = [ m_pData->m_pView frame ];

		const CGFloat width  = contentRect.size.width;
		const CGFloat height = contentRect.size.height;

		return { static_cast<int>( width ), static_cast<int>( height ) };
	}

	void RubyCocoaBackend::MoveWindow( int x, int y )
	{
		@autoreleasepool
		{
			const NSRect contentRect = [ m_pData->m_pView frame ];
			const NSRect dummyRect = NSMakeRect( x, RubyTransformYCocoa( y + contentRect.size.height - 1 ), 0, 0 );
			const NSRect frameRect = [ m_pData->m_pWindow frameRectForContentRect:dummyRect ];

			[ m_pData->m_pWindow setFrameOrigin:frameRect.origin ];
		}
	}

	void RubyCocoaBackend::SetTitle( const std::string& rTitle )
	{
		@autoreleasepool 
		{
			NSString* pNSText = @( rTitle.data() );

			[ m_pData->m_pWindow setTitle:pNSText ];
			[ m_pData->m_pWindow setMiniwindowTitle:pNSText ];
		}
	}

	void RubyCocoaBackend::SetTitle( const std::wstring& rTitle )
	{
		@autoreleasepool 
		{
			NSString* pNSText = RubyWideToNSString( rTitle );

			[ m_pData->m_pWindow setTitle:pNSText ];
			[ m_pData->m_pWindow setMiniwindowTitle:pNSText ];
		}
	}

	void RubyCocoaBackend::SetMousePos( double x, double y )
	{
		NSPoint pos = [ m_pData->m_pWindow mouseLocationOutsideOfEventStream ];
		const NSRect contentRect = [ m_pData->m_pView frame ];

		const NSRect localRect     = NSMakeRect( x, contentRect.size.height - y - 1, 0, 0 );
		const NSRect globalRect    = [ m_pData->m_pWindow convertRectToScreen:localRect ];
		const NSPoint globalPoint  = globalRect.origin;

		m_LockedMouseDelta.x += x - pos.x;
		m_LockedMouseDelta.y += y - contentRect.size.height + pos.y;

		CGWarpMouseCursorPosition( CGPointMake( globalPoint.x,
											  RubyTransformYCocoa( globalPoint.y ) ) );

		m_pWindow->IntrnlSetLastMousePos( { ( int ) x, ( int ) y } );

		if( m_pWindow->GetCursorMode() != RubyCursorMode::Locked )
		{
			CGAssociateMouseAndMouseCursorPosition( true );
		}
	}

	RubyVec2 RubyCocoaBackend::GetMousePos()
	{
		NSPoint pos = [ m_pData->m_pWindow mouseLocationOutsideOfEventStream ];
		NSRect contentRect = [ m_pData->m_pView frame ];

		return { static_cast<float>( pos.x ), static_cast<float>( contentRect.size.height - pos.y ) };
	}

	VkResult RubyCocoaBackend::CreateVulkanWindowSurface( VkInstance Instance, VkSurfaceKHR* pOutSurface )
	{
		VkMetalSurfaceCreateInfoEXT CreateInfo{ VK_STRUCTURE_TYPE_METAL_SURFACE_CREATE_INFO_EXT };
		CreateInfo.pLayer = m_pData->m_pMetalLayer;

		return vkCreateMetalSurfaceEXT( Instance, &CreateInfo, nullptr, pOutSurface );
	}

	void RubyCocoaBackend::SetMouseCursor( RubyCursorType Cursor, RubyMouseCursorSetReason Reason /*= RubyMouseCursorSetReason::User */ )
	{
		@autoreleasepool 
		{
			if( m_CurrentCursorType == Cursor )
				return;

			m_CurrentCursorType = Cursor;

			switch( Cursor ) 
			{
				case RubyCursorType::None:
				{
					// UpdateCursorIcon() hides the cursor.
					m_pData->m_pCursor = nil;
				} break;

                default:
				case RubyCursorType::Arrow:
				{
					m_pData->m_pCursor = [ NSCursor arrowCursor ];
				} break;

				case RubyCursorType::IBeam:
				{
					m_pData->m_pCursor = [ NSCursor IBeamCursor ];
				} break;

				case RubyCursorType::ResizeEW:
				{
					m_pData->m_pCursor = [ NSCursor resizeLeftRightCursor ];
				} break;

				case RubyCursorType::ResizeNS:
				{
					m_pData->m_pCursor = [ NSCursor resizeUpDownCursor ];
				} break;

				case RubyCursorType::ResizeNWSE:
				{
					m_pData->m_pCursor = [ NSCursor respondsToSelector:@selector( _windowResizeNorthWestSouthEastCursor ) ] ? [ NSCursor _windowResizeNorthWestSouthEastCursor ] : [ NSCursor closedHandCursor ];
				} break;

				case RubyCursorType::ResizeNESW:
				{
					m_pData->m_pCursor = [ NSCursor respondsToSelector:@selector( _windowResizeNorthEastSouthWestCursor ) ] ? [ NSCursor _windowResizeNorthEastSouthWestCursor ] : [ NSCursor closedHandCursor ];
				} break;

				case RubyCursorType::Hand:
				{
					m_pData->m_pCursor = [ NSCursor pointingHandCursor ];
				} break;

				case RubyCursorType::NotAllowed:
				{
					m_pData->m_pCursor = [ NSCursor operationNotAllowedCursor ];
				} break;
			}

			UpdateCursorIcon();
		}
	}

	void RubyCocoaBackend::UpdateCursorIcon()
	{
		const RubyCursorMode mode = m_pWindow->GetCursorMode();

		if( mode == RubyCursorMode::Locked || mode == RubyCursorMode::Hidden || m_CurrentCursorType == RubyCursorType::None )
		{
			RubyHideCursor();
			return;
		}

		RubyShowCursor();

		// Fall back to the default arrow.
		if( m_pData->m_pCursor == nil )
			m_pData->m_pCursor = [ NSCursor arrowCursor ];

		[ m_pData->m_pCursor set ];
	}

	void RubyCocoaBackend::DisableCursor() 
	{
		FindRestorePoint();
		RecenterMousePos();
		ConfigureClipRect();
		UpdateCursorIcon();

		CGAssociateMouseAndMouseCursorPosition( false );
	}

	void RubyCocoaBackend::FindRestorePoint() 
	{
		if( m_pWindow->GetLastCursorMode() < RubyCursorMode::Locked ) 
		{
			const auto mousePos = GetMousePos();
			m_MouseRestorePoint = { ( int ) mousePos.x, ( int ) mousePos.y };
		}
	}

	void RubyCocoaBackend::RecenterMousePos() 
	{
		const RubyIVec2 size = GetSize();
		SetMousePos( size.x / 2.0, size.y / 2.0 );
	}

	void RubyCocoaBackend::ConfigureClipRect() 
	{
	}

	void RubyCocoaBackend::SetLockedMouseDelta( float x, float y ) 
	{
		SetLockedMouseDelta( { x, y } );
	}

	void RubyCocoaBackend::SetLockedMouseDelta( const RubyVec2& rPosition ) 
	{
		m_LockedMouseDelta = rPosition;
	}

	void RubyCocoaBackend::SetMouseCursorMode( RubyCursorMode mode )
	{
		@autoreleasepool 
		{
			switch( mode ) 
			{
				case RubyCursorMode::Normal:
				{
					if( m_pWindow->GetLastCursorMode() == RubyCursorMode::Locked ) 
					{
						SetMousePos( m_MouseRestorePoint.x, m_MouseRestorePoint.y );

						// Rest the restore point and the locked mouse position.
						m_MouseRestorePoint = {};
						m_pWindow->m_LockedMousePosition = {};
					}

					SetMouseCursor( RubyCursorType::Arrow );

					UpdateCursorIcon();
				} break;

				case RubyCursorMode::Hidden:
				{
					UpdateCursorIcon();
				} break;

				case RubyCursorMode::Locked:
				{
					if( !Focused() )
						break;

					GetParent()->IntrnlSetLockedMousePos( GetMousePos().To<RubyIVec2>() );

					DisableCursor();
				} break;
			}
		}
	}

	void RubyCocoaBackend::SetClipboardText( const std::string& rTextData )
	{
		@autoreleasepool 
		{
			NSPasteboard* pPasteboard = [ NSPasteboard generalPasteboard ];
			[ pPasteboard declareTypes:@[ NSPasteboardTypeString ] owner:nil ];
			[ pPasteboard setString:[ NSString stringWithUTF8String:rTextData.data() ] forType:NSPasteboardTypeString ];
		}
	}

	void RubyCocoaBackend::SetClipboardText( const std::wstring& rTextData )
	{
		@autoreleasepool 
		{
			NSPasteboard* pPasteboard = [ NSPasteboard generalPasteboard ];
			[ pPasteboard declareTypes:@[ NSPasteboardTypeString ] owner:nil ];
			
			[ pPasteboard setString:RubyWideToNSString( rTextData ) forType:NSPasteboardTypeString ];
		}
	}

	std::string RubyCocoaBackend::GetClipboardText()
	{
		std::string result;

		@autoreleasepool 
		{
			NSPasteboard* pPasteboard = [ NSPasteboard generalPasteboard ];
			NSString* pAvailable = [ pPasteboard availableTypeFromArray: [ NSArray arrayWithObject:NSPasteboardTypeString ] ];
			
			if( ![ pAvailable isEqualToString:NSPasteboardTypeString ] )
				return result;

			NSString* pText = [ pPasteboard stringForType:NSPasteboardTypeString ];
			if( pText == nil )
				return result;

			const char* pUtf8Text = [ pText UTF8String ];

			if( pUtf8Text != nullptr )
				result = std::string( pUtf8Text );
		}

		return result;
	}

	std::wstring RubyCocoaBackend::GetClipboardTextW()
	{
		std::wstring result;
		@autoreleasepool 
		{
			NSPasteboard* pPasteboard = [ NSPasteboard generalPasteboard ];
			NSString* pAvailable = [ pPasteboard availableTypeFromArray: [ NSArray arrayWithObject:NSPasteboardTypeString ] ];
			
			if( ![ pAvailable isEqualToString:NSPasteboardTypeString ] )
				return result;

			NSString* pText = [ pPasteboard stringForType:NSPasteboardTypeString ];
			if( pText == nil )
				return result;

			NSData* data = [ pText dataUsingEncoding:NSUTF32LittleEndianStringEncoding ];

			if( data == nil )
				return result;

			const wchar_t* pChars = static_cast< const wchar_t* >( [ data bytes ] );

			const size_t count = [ data length ] / sizeof( wchar_t );
			result.assign( pChars, pChars + count );
		}

		return result;
	}

	bool RubyCocoaBackend::PendingClose()
	{
		return m_WindowClosed;
	}

	RubyVec2 RubyCocoaBackend::GetFramebufferScale() const
	{
		const float scale = ( float ) [ m_pData->m_pWindow backingScaleFactor ];
		return RubyVec2( scale, scale );
	}

	RubyIVec2 RubyCocoaBackend::GetFramebufferSize() const
	{
		// Size in pixels.
		const NSRect backingRect = [ m_pData->m_pView convertRectToBacking:[ m_pData->m_pView bounds ] ];

		return { static_cast< int >( backingRect.size.width ), static_cast< int >( backingRect.size.height ) };
	}

	void RubyCocoaBackend::Focus()
	{
		[ NSApp activateIgnoringOtherApps:YES ];
		[ m_pData->m_pWindow makeKeyAndOrderFront:nil ];
	}

	RubyIVec2 RubyCocoaBackend::GetWindowPos()
	{
		const NSRect contectRect = [ m_pData->m_pWindow contentRectForFrameRect:[ m_pData->m_pWindow frame ] ];
		
		return { static_cast< int >( contectRect.origin.x ), static_cast< int >( RubyTransformYCocoa( contectRect.origin.y + contectRect.size.height - 1 ) ) };
	}

	bool RubyCocoaBackend::MouseInRect()
	{
		@autoreleasepool
		{
			NSPoint mouse = [ NSEvent mouseLocation ];
			for( NSWindow *window in [ NSApp orderedWindows ] )
			{
				if ( ![ window isVisible ] )
					continue;

				if ( NSPointInRect( mouse, window.frame ) )
				{
					return true;
				}
			}
		}

		return false;
	}

	RubyMacOSData* RubyCocoaBackend::GetData() 
	{
		return m_pData;
	}

	void RubyCocoaBackend::FlashAttention()
	{
		[ NSApp requestUserAttention:NSCriticalRequest ];
	}

	void RubyCocoaBackend::SetIcon( Ref<class Texture2D> icon )
	{
	}

	std::vector<RubyMonitor> RubyCocoaBackend::GetMonitors() 
	{
		std::vector<RubyMonitor> monitors;

		@autoreleasepool
		{
			NSArray< NSScreen* >* pScreens = [ NSScreen screens ];

			// The screen with the menu bar is always the the primary display.
			NSScreen* pPrimaryScreen = [ pScreens firstObject ];

			for( NSScreen* pScreen in pScreens )
			{
				NSRect frame = [ pScreen frame ];
				NSRect workArea = [ pScreen visibleFrame ];
				NSString* pName = [ pScreen localizedName ];

				auto& rMonitor = monitors.emplace_back();
				rMonitor.WorkSize = {
                    static_cast< int >( workArea.size.width ),
                    static_cast< int >( workArea.size.height ) };
                
				rMonitor.WorkPosition = {
                    static_cast< int >( workArea.origin.x ),
                    static_cast< int >( RubyTransformYCocoa( workArea.origin.y + workArea.size.height - 1 ) ) };
                
				rMonitor.MonitorSize = {
                    static_cast< int >( frame.size.width ),
                    static_cast< int >( frame.size.height ) };
                
				rMonitor.MonitorPosition = {
                    static_cast< int >( frame.origin.x ),
                    static_cast< int >( RubyTransformYCocoa( frame.origin.y + frame.size.height - 1 ) ) };
                
				rMonitor.Primary = ( pPrimaryScreen == pScreen );
				
				NSData* data = [ pName dataUsingEncoding:NSUTF32LittleEndianStringEncoding ];
				if( data != nil )
				{
					const wchar_t* pChars = static_cast< const wchar_t* >( [ data bytes ] );

					const size_t count = [ data length ] / sizeof( wchar_t );
					rMonitor.Name.assign( pChars, pChars + count );
				}
			}
		}

		return monitors;
	}

}

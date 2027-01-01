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

//////////////////////////////////////////////////////////////////////////

template<typename Ty>
consteval auto SAT_MAKE_VERSION( Ty major, Ty minor, Ty patch ) { return ( ( ( ( unsigned int ) ( major ) ) << 22 ) | ( ( ( unsigned int ) ( minor ) ) << 12 ) | ( ( unsigned int ) ( patch ) ) ); }

// Current version is Release 1.0.1 (Release 1.0.1)
constexpr auto kSaturnVersion = SAT_MAKE_VERSION( 0, 2, 9 );

#define SAT_CURRENT_VERSION 8201U // Must match with kSaturnVersion
#define SAT_CURRENT_VERSION_STRING "1.0.1"
#define SAT_CURRENT_VERSION_BUILD_TAG "X32AP"

#define SAT_DECODE_VERSION(source, major, minor, patch) \
patch = (source) & 0xFF; \
minor = ((source) >> 12) & 0x3FF;\
major = (source) >> 22

#define SAT_DECODE_VER_STRING( sourceVersion, string ) \
{ \
uint32_t major, minor, patch; \
SAT_DECODE_VERSION( sourceVersion, major, minor, patch ); \
string = std::format( "{0}.{1}.{2}", major, minor, patch ); \
}

//////////////////////////////////////////////////////////////////////////
// Past versions
// 
// we have two sets because sometimes using a constexpr can be beneficial
// but if we do so we lose doing anything with the preprocessor.
// So thats why we have both sets.

constexpr auto kAlpha010VersionNum = SAT_MAKE_VERSION( 0, 1, 0 );
constexpr auto kAlpha011VersionNum = SAT_MAKE_VERSION( 0, 1, 1 );
constexpr auto kAlpha012VersionNum = SAT_MAKE_VERSION( 0, 1, 2 );
constexpr auto kAlpha013VersionNum = SAT_MAKE_VERSION( 0, 1, 3 );
constexpr auto kAlpha014VersionNum = SAT_MAKE_VERSION( 0, 1, 4 );
constexpr auto kAlpha020VersionNum = SAT_MAKE_VERSION( 0, 2, 0 );
constexpr auto kAlpha021VersionNum = SAT_MAKE_VERSION( 0, 2, 1 );
constexpr auto kAlpha022VersionNum = SAT_MAKE_VERSION( 0, 2, 2 );
constexpr auto kAlpha023VersionNum = SAT_MAKE_VERSION( 0, 2, 3 );
constexpr auto kAlpha024VersionNum = SAT_MAKE_VERSION( 0, 2, 4 );
constexpr auto kAlpha025VersionNum = SAT_MAKE_VERSION( 0, 2, 5 );
constexpr auto kAlpha026VersionNum = SAT_MAKE_VERSION( 0, 2, 6 );
constexpr auto kAlpha027VersionNum = SAT_MAKE_VERSION( 0, 2, 7 );
constexpr auto kRelease100VersionNum = SAT_MAKE_VERSION( 0, 2, 8 );
constexpr auto kRelease101VersionNum = SAT_MAKE_VERSION( 0, 2, 9 );

#define SAT_VERSION_A_0_1_0 4096U /* SAT_MAKE_VERISON( 0, 1, 0 ) */
#define SAT_VERSION_A_0_1_1 4097U /* SAT_MAKE_VERISON( 0, 1, 1 ) */
#define SAT_VERSION_A_0_1_2 4098U /* SAT_MAKE_VERISON( 0, 1, 2 ) */
#define SAT_VERSION_A_0_1_3 4099U /* SAT_MAKE_VERISON( 0, 1, 3 ) */
#define SAT_VERSION_A_0_1_4 4100U /* SAT_MAKE_VERISON( 0, 1, 4 ) */
#define SAT_VERSION_A_0_2_0 8192U /* SAT_MAKE_VERISON( 0, 2, 0 ) */
#define SAT_VERSION_A_0_2_1 8193U /* SAT_MAKE_VERISON( 0, 2, 1 ) */
#define SAT_VERSION_A_0_2_2 8194U /* SAT_MAKE_VERISON( 0, 2, 2 ) */
#define SAT_VERSION_A_0_2_3 8195U /* SAT_MAKE_VERISON( 0, 2, 3 ) */
#define SAT_VERSION_A_0_2_4 8196U /* SAT_MAKE_VERISON( 0, 2, 4 ) */
#define SAT_VERSION_A_0_2_5 8197U /* SAT_MAKE_VERISON( 0, 2, 5 ) */
#define SAT_VERSION_A_0_2_6 8198U /* SAT_MAKE_VERISON( 0, 2, 6 ) */
#define SAT_VERSION_A_0_2_7 8199U /* SAT_MAKE_VERISON( 0, 2, 7 ) */
#define SAT_VERSION_X_1_0_0 8200U /* SAT_MAKE_VERISON( 0, 2, 8 ) */
#define SAT_VERSION_X_1_0_1 8201U /* SAT_MAKE_VERISON( 0, 2, 9 ) */

static_assert( SAT_VERSION_A_0_1_0 == kAlpha010VersionNum, "SAT_VERSION_A_0_1_0 and its constexpr counterpart doesn't match!" );
static_assert( SAT_VERSION_A_0_1_1 == kAlpha011VersionNum, "SAT_VERSION_A_0_1_1 and its constexpr counterpart doesn't match!" );
static_assert( SAT_VERSION_A_0_1_2 == kAlpha012VersionNum, "SAT_VERSION_A_0_1_2 and its constexpr counterpart doesn't match!" );
static_assert( SAT_VERSION_A_0_1_3 == kAlpha013VersionNum, "SAT_VERSION_A_0_1_3 and its constexpr counterpart doesn't match!" );
static_assert( SAT_VERSION_A_0_1_4 == kAlpha014VersionNum, "SAT_VERSION_A_0_1_4 and its constexpr counterpart doesn't match!" );

static_assert( SAT_VERSION_A_0_2_0 == kAlpha020VersionNum, "SAT_VERSION_A_0_2_0 and its constexpr counterpart doesn't match!" );
static_assert( SAT_VERSION_A_0_2_1 == kAlpha021VersionNum, "SAT_VERSION_A_0_2_1 and its constexpr counterpart doesn't match!" );
static_assert( SAT_VERSION_A_0_2_2 == kAlpha022VersionNum, "SAT_VERSION_A_0_2_2 and its constexpr counterpart doesn't match!" );
static_assert( SAT_VERSION_A_0_2_3 == kAlpha023VersionNum, "SAT_VERSION_A_0_2_3 and its constexpr counterpart doesn't match!" );
static_assert( SAT_VERSION_A_0_2_4 == kAlpha024VersionNum, "SAT_VERSION_A_0_2_4 and its constexpr counterpart doesn't match!" );
static_assert( SAT_VERSION_A_0_2_5 == kAlpha025VersionNum, "SAT_VERSION_A_0_2_5 and its constexpr counterpart doesn't match!" );
static_assert( SAT_VERSION_A_0_2_6 == kAlpha026VersionNum, "SAT_VERSION_A_0_2_6 and its constexpr counterpart doesn't match!" );
static_assert( SAT_VERSION_A_0_2_7 == kAlpha027VersionNum, "SAT_VERSION_A_0_2_7 and its constexpr counterpart doesn't match!" );

static_assert( SAT_VERSION_X_1_0_0 == kRelease100VersionNum, "SAT_VERSION_X_1_0_0 and its constexpr counterpart doesn't match!" );
static_assert( SAT_VERSION_X_1_0_1 == kRelease101VersionNum, "SAT_VERSION_X_1_0_1 and its constexpr counterpart doesn't match!" );

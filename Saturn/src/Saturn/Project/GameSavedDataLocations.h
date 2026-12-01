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

namespace Saturn {

	//
	// Dist only.
	// 
	// Valid locations where the game (project)
	// should save data.
	// 
	// This applies to a player's game save,
	// player's tiering options and anything
	// else that relates to the player while
	// playing the game in Dist.
	// 
	// This is completely unrelated on
	// development configurations.
	//
	enum class GameSavedDataLocation : uint8_t
	{
		//
		// If this option is specified then the game
		// will output saved data in the same directory
		// that game is installed in.
		// 
		// e.g. MyGame/Saved/{online_subsystem_usr_id}/some_save_data.xxx
		//
		SavedDirectory,

		//
		// Store the save data in the current users local
		// app data folder.
		//
		AppData,

		//
		// Store the save data in the users Documents folder
		//
		Documents,

		//
		// Stored on the cloud via the project's
		// online subsystem.
		//
		OnlineSubSystemStorage,

		// Max value for serialisation
		MaxValue = OnlineSubSystemStorage,

		// Max value for looping
		MaxValueForLooping = OnlineSubSystemStorage + 1
	};

	namespace Auxiliary {

		inline std::filesystem::path GetPathFromSavedDataLocation( GameSavedDataLocation loc ) 
		{
			switch( loc )
			{
				case GameSavedDataLocation::SavedDirectory: 
				{
					return std::filesystem::current_path() / "Saved";
				}

				case GameSavedDataLocation::AppData:
				{
					return Application::Get()->GetAppDataFolder() / "Saved";
				}

				case GameSavedDataLocation::Documents:
				{
					return Application::Get()->GetUserDocumentsFolder() / "Saved";
				}

				// TODO: I'll do this later.
				case GameSavedDataLocation::OnlineSubSystemStorage:
					break;
				default:
					break;
			}

			// If we get here all we're gonna do is return the working path.
			return std::filesystem::current_path();
		}

		inline std::string_view SavedDataLocationToString( GameSavedDataLocation loc ) 
		{
			switch( loc )
			{
				default: break;

				case GameSavedDataLocation::SavedDirectory:
				{
					return "Saved Directory (in game root path)";
				}

				case GameSavedDataLocation::AppData:
				{
					return "App Data";
				}

				case GameSavedDataLocation::Documents:
				{
					return "User's Documents";
				}

				case GameSavedDataLocation::OnlineSubSystemStorage:
				{
#if defined(SAT_WITH_STEAM)
					return "Steam Cloud";
#else
					return "Online subsystem storage";
#endif
				}
			}

			return "Invalid type!";
		}
	}
	
}

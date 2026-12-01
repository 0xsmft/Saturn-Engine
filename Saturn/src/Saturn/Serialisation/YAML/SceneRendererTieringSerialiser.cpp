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
#include "SceneRendererTieringSerialiser.h"

#include "Saturn/Project/Project.h"

#include <yaml-cpp/yaml.h>

namespace Saturn {

	void SceneRendererTieringSerialiser::Serialise( const SceneRendererTiering& rTiering )
	{
		YAML::Emitter out;

		out << YAML::BeginMap;
		out << "Tiering";

		out << YAML::BeginMap;

		{
			out << YAML::Key << "VSync" << YAML::Value << rTiering.VSync;
			out << YAML::Key << "WindBF" << YAML::Value << rTiering.WindowFullscreen;
			out << YAML::Key << "AA" << YAML::Value << rTiering.AntiAliasing;

			out << YAML::Key << "ShdQuailty" << YAML::Value << ( uint16_t ) rTiering.ShadowQuailty;
			out << YAML::Key << "AOQuailty" << YAML::Value << ( uint16_t ) rTiering.AOQuailty;
		}

		out << YAML::EndMap; // Tiering
		out << YAML::EndMap; // Root

		auto basePath = Auxiliary::GetPathFromSavedDataLocation( Project::GetActiveProject()->GetSavedDataLocation() );
		basePath /= "TieringOptions.yml";

		std::ofstream fout( basePath );
		fout << out.c_str();
		fout.close();
	}

	std::optional<SceneRendererTiering> SceneRendererTieringSerialiser::Deserialise()
	{
		auto basePath = Auxiliary::GetPathFromSavedDataLocation( Project::GetActiveProject()->GetSavedDataLocation() );
		basePath /= "TieringOptions.yml";

		std::ifstream fileIn( basePath );
		std::stringstream ss;
		ss << fileIn.rdbuf();

		YAML::Node data = YAML::Load( ss.str() );

		if( data.IsNull() )
			return std::nullopt;

		const auto tieringData = data[ "Tiering" ];
		if( tieringData.IsNull() )
			return std::nullopt;

		SceneRendererTiering tiering{};

		const auto readTierOptions = []( const YAML::Node& rNode, const std::string& rKey ) -> TierOptions
		{
			TierOptions option = TierOptions::Off;

			uint16_t rawValue = rNode[ rKey ].as<uint16_t>( 0 );
			if( rawValue > ( uint16_t ) TierOptions::MaxValue )
			{
				option = TierOptions::Off;

				SAT_CORE_WARN( "[SceneRendererTieringSerialiser]: Skipping invalid tier option of value {0}, too big! Max value is {1}. Will be set to Off", rawValue, ( uint16_t ) TierOptions::MaxValue );
			}
			else
			{
				option = ( TierOptions ) rawValue;
			}

			return option;
		};

		tiering.VSync            = tieringData[ "VSync" ].as<bool>( true );
		tiering.WindowFullscreen = tieringData[ "WindBF" ].as<bool>( true );
		tiering.AntiAliasing     = tieringData[ "AA" ].as<bool>( true );
		tiering.ShadowQuailty    = readTierOptions( tieringData, "ShdQuailty" );
		tiering.AOQuailty        = readTierOptions( tieringData, "AOQuailty" );
		
		return tiering;
	}

}

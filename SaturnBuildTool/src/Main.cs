using System.Reflection;

[assembly: AssemblyCopyright( "Copyright (c) 2020 - 2026 0xsmft" )]

#if SAT_BUILDTOOOL_NETFRAMEWORK
[assembly: AssemblyTitle( "Saturn Build Tool" )]
[assembly: AssemblyCompany( "0xsmft" )]
[assembly: AssemblyProduct( "Saturn" )]
[assembly: AssemblyFileVersion( "5.1.0" )]
[assembly: AssemblyInformationalVersion( "5.1.0" )]
#endif

namespace SaturnBuildTool
{
    static class EntryPoint
    {
        static int Main( string[] args )
        {
            Application app = new Application( args );

            if( app.Init() )
            {
                app.Run();
            }

            return ( int ) app.ExitCode;
        }
    }
}

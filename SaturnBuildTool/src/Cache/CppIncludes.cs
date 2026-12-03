using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;

namespace SaturnBuildTool
{
    public static class CppIncludes
    {
        private static readonly string INCLUDES_TEXT = "include";

        private static readonly object s_IncludeDirsLock = new object();
        private static List<string> s_IncludeDirs;

        private static List<string> GetIncludeDirs()
        {
            lock( s_IncludeDirsLock )
            {
                if( s_IncludeDirs != null )
                    return s_IncludeDirs;

                var dirs = new List<string>();
                var seen = new HashSet<string>( StringComparer.OrdinalIgnoreCase );

                void Add( string dir )
                {
                    if( string.IsNullOrEmpty( dir ) )
                        return;

                    try
                    {
                        // The compiler runs from the project root,
                        // so relative include directories are relative to it.
                        string full = Path.IsPathRooted( dir ) ? dir : Path.Combine( Shared.ProjectInfo.RootDirectory, dir );
                        full = Path.GetFullPath( full );

                        if( seen.Add( full ) )
                            dirs.Add( full );
                    }
                    catch( Exception )
                    {
                    }
                }

                if( Shared.CurrentBuildTarget != null )
                {
                    foreach( var kv in Shared.CurrentBuildTarget.Modules )
                    {
                        foreach( var dir in kv.Value.ModuleRules.Includes )
                            Add( dir );
                    }
                }

                if( Shared.TargetToBuild != null )
                {
                    foreach( var dir in Shared.TargetToBuild.Includes )
                        Add( dir );
                }

                s_IncludeDirs = dirs;
                return s_IncludeDirs;
            }
        }

        private static string TryFile( string directory, string relativePath )
        {
            try
            {
                string candidate = Path.Combine( directory, relativePath );
                if( File.Exists( candidate ) )
                    return Path.GetFullPath( candidate );
            }
            catch( Exception )
            {
                // Ignore malformed paths.
            }

            return null;
        }

        // Include name -> resolved path in the include directories (null if not found).
        private static readonly Dictionary<string, string> s_IncludeDirResolveCache = new Dictionary<string, string>( StringComparer.OrdinalIgnoreCase );

        public static string TryResolve( string unresolvedInc, string includingFile )
        {
            string localDir = Path.GetDirectoryName( includingFile );
            if( !string.IsNullOrEmpty( localDir ) )
            {
                string local = TryFile( localDir, unresolvedInc );
                if( local != null )
                    return local;
            }

            lock( s_IncludeDirResolveCache )
            {
                if( s_IncludeDirResolveCache.TryGetValue( unresolvedInc, out string cached ) )
                    return cached;
            }

            string resolved = null;
            foreach( var dir in GetIncludeDirs() )
            {
                resolved = TryFile( dir, unresolvedInc );
                if( resolved != null )
                    break;
            }

            lock( s_IncludeDirResolveCache )
            {
                s_IncludeDirResolveCache[ unresolvedInc ] = resolved;
            }

            return resolved;
        }

        private static string ResolveInc( string unresolvedInc, string includingFile )
        {
            return TryResolve( unresolvedInc, includingFile ) ?? unresolvedInc;
        }

        public static List<string> ParseAllIncludes( string filePath )
        {
            var result = new List<string>();
            var visited = new HashSet<string>( StringComparer.OrdinalIgnoreCase );

            void Recurse( string path )
            {
                if( !visited.Add( path ) )
                    return;

                foreach( var inc in ParseImmediateIncludes( path ) )
                {
                    if( inc != null )
                    {
                        result.Add( inc );
                        Recurse( inc );
                    }
                }
            }

            Recurse( filePath );
            return result;
        }

        public static List<string> ParseImmediateIncludes( string filePath )
        {
            List<string> includes = new List<string>();
            HashSet<string> seenIncludes = new HashSet<string>( StringComparer.OrdinalIgnoreCase );

            string fileText = File.ReadAllText( filePath );
            int lineCount = fileText.Length;

            for( int i = 0; i < lineCount; i++ )
            {
                // Skip single-line comments
                if( i < lineCount - 1 && fileText[ i ] == '/' && fileText[ i + 1 ] == '/' )
                {
                    i += 2;
                    while( i < lineCount && fileText[ i ] != '\n' )
                        i++;
                    continue;
                }

                // Skip multi-line comments
                if( i < lineCount - 1 && fileText[ i ] == '/' && fileText[ i + 1 ] == '*' )
                {
                    i += 2;
                    while( i < lineCount - 1 && !( fileText[ i ] == '*' && fileText[ i + 1 ] == '/' ) )
                        i++;
                    i += 2; // Skip '*/'
                    continue;
                }

                // Look for preprocessor directive
                if( fileText[ i ] != '#' )
                    continue;

                // Read all until preprocessor instruction begin
                if( fileText[ i ] != '#' )
                    continue;

                // Skip spaces and tabs
                while( ++i < lineCount && ( fileText[ i ] == ' ' || fileText[ i ] == '\t' ) )
                {
                }

                // Skip anything other than 'include' text
                if( i + INCLUDES_TEXT.Length >= lineCount )
                    break;
                var token = fileText.Substring( i, INCLUDES_TEXT.Length );
                if( token != INCLUDES_TEXT )
                    continue;
                i += INCLUDES_TEXT.Length;

                // Skip all before path start
                while( ++i < lineCount && fileText[ i ] != '\n' && fileText[ i ] != '"' && fileText[ i ] != '<' )
                {
                }

                // Skip all until path end
                var includeStart = i;
                while( ++i < lineCount && fileText[ i ] != '\n' && fileText[ i ] != '"' && fileText[ i ] != '>' )
                {
                }

                // Extract included file path
                var includedFile = fileText.Substring( includeStart, i - includeStart );
                includedFile = includedFile.Trim();
                if( includedFile.Length == 0 )
                    continue;

                includedFile = includedFile.Substring( 1, includedFile.Length - 1 );

                string fullPath = ResolveInc( includedFile, filePath );

                if( fullPath == null )
                {
                    Debugger.Break();
                    continue;
                }

                if( seenIncludes.Add( fullPath ) )
                {
                    includes.Add( fullPath );
                }
            }

            return includes;
        }
    }
}

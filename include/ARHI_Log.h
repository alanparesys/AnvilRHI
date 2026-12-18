#pragma once

#include <iostream>
#include <string>

namespace ARHI
{
    enum class ELogLevel
    {
        Info,
        Warning,
        Error
    };

    class Logger
    {
    public:
        static inline bool Enabled = true;

        static void Log( ELogLevel level, const std::string &message )
        {
            if ( !Enabled && level != ELogLevel::Error )
                return;

            switch ( level )
            {
                case ELogLevel::Info:
                    std::cout << "[AnvilRHI][INFO] " << message << '\n';
                    break;
                case ELogLevel::Warning:
                    std::cout << "[AnvilRHI][WARN] " << message << '\n';
                    break;
                case ELogLevel::Error:
                    std::cerr << "[AnvilRHI][ERROR] " << message << '\n';
                    break;
            }
        }

        static void Info( const std::string &message ) { Log( ELogLevel::Info, message ); }
        static void Warn( const std::string &message ) { Log( ELogLevel::Warning, message ); }
        static void Error( const std::string &message ) { Log( ELogLevel::Error, message ); }
    };
} // namespace ARHI
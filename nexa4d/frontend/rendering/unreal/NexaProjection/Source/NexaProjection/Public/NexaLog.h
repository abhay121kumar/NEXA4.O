// NEXA's debug log inside the Unreal application (owner rule 2026-09-27, the company's log format).
//
// Every NEXA line the Studio writes goes through the one logger in backend/libs/foundation/logger.hpp, so it lands in
// logs/app/nexa-studio<ddmmyyyy>.txt with WHEN | level | line | file | function | WHAT - and the logger's console
// handler, installed at module start-up, forwards each line once to Unreal's own log (UE_LOG) so nothing that used to
// appear there disappears. One source, two surfaces.
//
//   NEXA_UE_LOG(Display, TEXT("NexaPrompt: \"%s\""), *Words);
//
// replaces UE_LOG(LogTemp, Display, TEXT(...), ...) one for one: the same printf format and arguments, the verbosity
// mapped to a level (Display -> Info, Warning -> Warning, Error -> Error, Verbose/VeryVerbose -> Debug, Fatal -> Critical).
#pragma once

#include "CoreMinimal.h"

#include <string>

#include "nexa/foundation/logger.hpp"

inline nexa::foundation::LogLevel NexaLogLevelFor(ELogVerbosity::Type Verbosity)
{
	switch (Verbosity)
	{
		case ELogVerbosity::Fatal: return nexa::foundation::LogLevel::Critical;
		case ELogVerbosity::Error: return nexa::foundation::LogLevel::Error;
		case ELogVerbosity::Warning: return nexa::foundation::LogLevel::Warning;
		case ELogVerbosity::Verbose: case ELogVerbosity::VeryVerbose: return nexa::foundation::LogLevel::Debug;
		default: return nexa::foundation::LogLevel::Info;
	}
}

/** The logger's console handler: one NEXA line -> one UE_LOG line, at the matching verbosity. */
inline void NexaForwardToUnrealLog(nexa::foundation::LogLevel Level, const std::string& Text)
{
	const FString Line(UTF8_TO_TCHAR(Text.c_str()));
	switch (Level)
	{
		case nexa::foundation::LogLevel::Critical:
		case nexa::foundation::LogLevel::Error: UE_LOG(LogTemp, Error, TEXT("%s"), *Line); break;
		case nexa::foundation::LogLevel::Warning: UE_LOG(LogTemp, Warning, TEXT("%s"), *Line); break;
		case nexa::foundation::LogLevel::Debug: UE_LOG(LogTemp, Log, TEXT("%s"), *Line); break;
		default: UE_LOG(LogTemp, Display, TEXT("%s"), *Line); break;
	}
}

#define NEXA_UE_LOG(Verbosity, Format, ...) \
	::nexa::foundation::Logger::instance().log(NexaLogLevelFor(ELogVerbosity::Verbosity), __FILE__, __func__, __LINE__, \
	                                          std::string(TCHAR_TO_UTF8(*FString::Printf(Format, ##__VA_ARGS__))))

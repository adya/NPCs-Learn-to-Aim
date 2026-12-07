#pragma once

/// The log level and the logging of the loaded options.
namespace NLA::Options
{
	/// The log level that the INIs other than the menu's set.
	extern spdlog::level::level_enum baseLogLevel;

	/// The level all the INIs set. Usable before the log exists.
	spdlog::level::level_enum LogLevel();

	/// The level the INI sets, `info` if it sets none.
	spdlog::level::level_enum ReadLogLevel(const CSimpleIniA& ini);
	void                      SetLogLevelValue(CSimpleIniA& ini, spdlog::level::level_enum level);
	void                      ApplyLogLevel(spdlog::level::level_enum level);

	void LogOptionsHeader();
	void LogOptions();
}

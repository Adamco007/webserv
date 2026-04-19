#ifndef LOGGER_HPP
#define LOGGER_HPP


#define C_BLACK "\001\033[30m\002"		/* - Black color */
#define C_RED "\001\033[31m\002"		/* - Red color */
#define C_GREEN "\001\033[32m\002"		/* - Green color */
#define C_YELLOW "\001\033[33m\002"		/* - Yellow color */
#define C_BLUE "\001\033[34m\002"		/* Blue - color */
#define C_MAGENTA "\001\033[35m\002"	/* - Magenta color */
#define C_CYAN "\001\033[36m\002"		/* - Cyan color */
#define C_WHITE "\001\033[37m\002"		/* - White color */
#define C_GRAY "\001\033[90m\002"		/* - Gray color */
#define C_LIGHT_GRAY "\001\033[37m\002" /* - Light gray color */
#define C_BEIGE "\001\033[93m\002"		/* - Beige color */
#define C_RESET "\001\033[0m\002"		/* - Reset color */

#include "../libraries/webserver.hpp"
#include <map>
#include <string>
#include <iostream>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <ctime>
#include <vector>
#include <cstdio>
#include <cerrno>
#include <cstring>
#include <cstdlib>

#define DEFAULT_LOG_STATE true
#define DEFAULT_LOG_FILE_STATE false
#define DEFAULT_LOG_DEBUG_STATE false

class Logger
{
public:
	enum LogLevel
	{
		FATAL = 0,
		ERROR,
		WARNING,
		INFO,
		TRACE,
		DEBUG,
	};
	static void log(LogLevel level, const char *msg, ...);

	static void setLogState(bool state);
	static void setLogFileState(bool state);
	static void setLogDebugState(bool state);

	static bool getLogState(void);
	static bool getLogFileState(void);
	static bool getLogDebugState(void);
	static std::string getLogFileName(void);
	static std::string getLogLevelStr(LogLevel level);
	static std::string getLogLevelColor(LogLevel level);


private:
	static bool _logState;
	static bool _logFileState;
	static bool _logDebugState;
	static std::string _logFileName;
	static std::map<Logger::LogLevel, std::string> _logLevelStr;
	static std::map<Logger::LogLevel, std::string> _logLevelColor;

	static std::string _generateLogFileName(void);
	static std::map<Logger::LogLevel, std::string> _generateLogLevelStr(void);
	static std::map<Logger::LogLevel, std::string> _generateLogLevelColor(void);
	static std::string _formater(Logger::LogLevel level, const char *msg, std::string time, bool colored = true);
	static void _printLog(Logger::LogLevel level, const char *msg, std::string time);
	static void _writeLogInFile(LogLevel level, const char *msg, std::string time);
};

#endif
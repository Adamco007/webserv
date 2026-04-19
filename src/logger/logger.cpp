#include "logger.hpp"
#include <stdarg.h>

bool Logger::_logState = DEFAULT_LOG_STATE;

bool Logger::_logFileState = DEFAULT_LOG_FILE_STATE;

bool Logger::_logDebugState = DEFAULT_LOG_DEBUG_STATE;

std::string Logger::_logFileName = Logger::_generateLogFileName();

std::map<Logger::LogLevel, std::string> Logger::_logLevelStr = Logger::_generateLogLevelStr();

std::map<Logger::LogLevel, std::string> Logger::_logLevelColor = Logger::_generateLogLevelColor();

std::string Logger::_generateLogFileName(void)
{
	std::time_t t = std::time(NULL);
	char buffer[80];
	std::strftime(buffer, sizeof(buffer), "webserv_%Y-%m-%d_%H-%M-%S.log", std::localtime(&t));
	return (std::string(buffer));
}

std::map<Logger::LogLevel, std::string> Logger::_generateLogLevelStr(void)
{
	std::map<Logger::LogLevel, std::string> logLevelStr;

	logLevelStr[Logger::FATAL] = "FATAL";
	logLevelStr[Logger::ERROR] = "ERROR";
	logLevelStr[Logger::WARNING] = "WARNING";
	logLevelStr[Logger::INFO] = "INFO";
	logLevelStr[Logger::TRACE] = "TRACE";
	logLevelStr[Logger::DEBUG] = "DEBUG";

	return (logLevelStr);
}

std::map<Logger::LogLevel, std::string> Logger::_generateLogLevelColor(void)
{
	std::map<Logger::LogLevel, std::string> logLevelColor;

	logLevelColor[Logger::FATAL] = C_RED;
	logLevelColor[Logger::ERROR] = C_RED;
	logLevelColor[Logger::WARNING] = C_YELLOW;
	logLevelColor[Logger::INFO] = C_GREEN;
	logLevelColor[Logger::TRACE] = C_MAGENTA;
	logLevelColor[Logger::DEBUG] = C_CYAN;

	return (logLevelColor);
}

std::string Logger::_formater(Logger::LogLevel level, const char *msg, std::string time, bool colored)
{
	std::string formatedMsg;

	if (colored == true)
		formatedMsg += Logger::getLogLevelColor(level);
	formatedMsg += "[" + Logger::getLogLevelStr(level) + "]\t";
	formatedMsg += time + " : " + msg;
	if ((level == Logger::FATAL) && errno != 0)
		formatedMsg += ": " + static_cast<std::string>(std::strerror(errno));
	if (colored == true)
		formatedMsg += C_RESET;

	return (formatedMsg);
}


void Logger::_printLog(Logger::LogLevel level, const char *msg, std::string time)
{
	std::cout << Logger::_formater(level, msg, time) << std::endl;
}


void Logger::_writeLogInFile(Logger::LogLevel level, const char *msg, std::string time)
{
	if (mkdir("logs", 0777) == -1 && errno != EEXIST)
	{
		std::cerr << "Error: " << std::strerror(errno) << std::endl;
		return;
	}
	int file = open(("logs/" + Logger::getLogFileName()).c_str(), O_CREAT | O_WRONLY | O_APPEND, 0666);
	std::string log = Logger::_formater(level, msg, time, false);
	write(file, log.c_str(), log.size());
	write(file, "\n", 1);
	close(file);
}


void Logger::log(Logger::LogLevel level, const char *msg, ...)
{
	if(level != Logger::ERROR && level != Logger::FATAL)
		return ;
	if (Logger::getLogState() == false || (level == Logger::DEBUG && Logger::getLogDebugState() == false))
		return;

	const int initialBufferSize = 1024;
	std::vector<char> buffer(initialBufferSize);

	va_list args;
	va_start(args, msg);
	int size = vsnprintf(buffer.data(), buffer.size(), msg, args);
	va_end(args);

	if (size < 0)
	{
		return;
	}

	while (size >= static_cast<int>(buffer.size()))
	{
		buffer.resize(buffer.size() * 2);
		va_start(args, msg);
		size = vsnprintf(buffer.data(), buffer.size(), msg, args);
		va_end(args);
	}

	std::time_t t = std::time(NULL);
	char timeBuffer[80];
	std::strftime(timeBuffer, sizeof(timeBuffer), "%Y-%m-%d %H:%M:%S", std::localtime(&t));

	// Print the log

	Logger::_printLog(level, buffer.data(), timeBuffer);

	if (Logger::getLogFileState() == true)
		Logger::_writeLogInFile(level, buffer.data(), timeBuffer);
	
	// throw if level is FATAL
	// if (level == Logger::FATAL)
	// 	throw std::runtime_error(buffer.data());
}


void Logger::setLogState(bool state)
{
	Logger::_logState = state;
}


void Logger::setLogFileState(bool state)
{
	Logger::_logFileState = state;
}


void Logger::setLogDebugState(bool state)
{
	Logger::_logDebugState = state;
}


bool Logger::getLogState(void)
{
	return (Logger::_logState);
}


bool Logger::getLogFileState(void)
{
	return (Logger::_logFileState);
}


bool Logger::getLogDebugState(void)
{
	return (Logger::_logDebugState);
}


std::string Logger::getLogFileName(void)
{
	return (Logger::_logFileName);
}


std::string Logger::getLogLevelStr(Logger::LogLevel level)
{
	return (Logger::_logLevelStr[level]);
}


std::string Logger::getLogLevelColor(Logger::LogLevel level)
{
	return (Logger::_logLevelColor[level]);
}



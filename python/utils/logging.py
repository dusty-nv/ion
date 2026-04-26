"""
Colorized logging utilities with support for terminal and file output.

This module provides a simple interface for configuring Python's logging system
with colored output and optional file logging. It's designed to work seamlessly
with jsonargparse for configuration via CLI, config files, and environment variables.

Example usage:
    from ion.utils import Log
    
    # Configure logging with color and optional file output (returns root logger)
    log = Log.config(level="DEBUG", file="app.log", datefmt="%y-%m-%d %H:%M:%S")

    # Log messages with the root logger (or use getLogger() to create another)
    log.info("This appears in both terminal and file")
    log.debug("Debug message")
"""
import logging
import sys

from termcolor import colored
from jsonargparse import ArgumentParser


# Default logging config
LOG_LEVEL_DEFAULT = 'INFO'
LOG_FILE_DEFAULT = None
LOG_STYLE_DEFAULT = '{'
LOG_FORMAT_DEFAULT = '[{asctime}][{process}] {name} {levelname}: {message}'
LOG_DATEFMT_DEFAULT = '%y-%m-%d %H:%M:%S'


# Color mapping for log levels
LOG_COLORS = {
    'DEBUG': 'cyan',
    'INFO': 'green',
    'WARNING': 'yellow',
    'ERROR': 'red',
    'CRITICAL': 'magenta',
}

# Color of the message prefix (before the level name)
LOG_COLOR_PREFIX = 'dark_grey'


class Log:
    """
    Logging utilities for configuring application logs with colorized output,
    writing to disk, and parsing options from the command-line and config files.
    """
    def __new__(cls, name: str=None):
        """
        Alias for `logging.getLogger()` that gets a logger instance with the configured settings.

        Args:
            name (str): The name for the logger - by default if None, returns the root logger.

        Returns:
            logging.Logger: A logger instance with the configuration applied by Log.config()
        
        Example:
            log = Log(__name__)
            log.info("Application started")
            log.error("An error occurred")
        """
        return logging.getLogger(name)

    @staticmethod
    def config(level: str=LOG_LEVEL_DEFAULT, file: str=LOG_FILE_DEFAULT, 
               format: str=LOG_FORMAT_DEFAULT, datefmt: str=LOG_DATEFMT_DEFAULT,
               style: str=LOG_STYLE_DEFAULT, name: str=None, **kwargs):
        """
        Configure the logging system with output formatting options.
        
        This function sets up and returns a logger with both terminal (and optionally file)
        output. The terminal output will have colored log levels based on severity.

        Args:
            level (str): The logging level. One of: DEBUG, INFO, WARNING, ERROR, CRITICAL
            file (str): Optional path to a log file. If provided, logs will also be written to this file.
            format (str): The format string for log messages (using f-string {} style)
            datefmt (str): The date format string for {asctime} components.
            style (str): The style of variable delimiter used in the format strings - one of '%', '{' or '$'
            name (str): The name of the logger to create (or by default returns the root logger)

        Returns:
            logging.Logger: The logger instance with the configuration applied, either the
                            root logger or one created with 'name' if that argument is set.

        Example:
            # Configure with default settings (INFO level, terminal only)
            Log.config()
            
            # Configure with file output
            Log.config(level="DEBUG", file="myapp.log")
            
            # Configure with custom format
            Log.config(format="{asctime} - {name} - {levelname}: {message}")
        """
        if kwargs.get('log_level', None):
            level = kwargs['log_level']

        if kwargs.get('log_file', None):
            file = kwargs['log_file']

        if kwargs.get('debug', None):
            level = 'DEBUG'

        # Convert level string to logging level
        if isinstance(level, str):
            level = level.upper()
            if level not in logging._nameToLevel:
                raise ValueError(f"Invalid log level: {level}. Must be one of: {list(logging._nameToLevel.keys())}")
            level = logging._nameToLevel[level]
        
        # Create formatter with color support
        formatter = LogColorFormatter(fmt=format, datefmt=datefmt, style=style)
        
        # Get the root logger
        root_logger = logging.getLogger()
        root_logger.setLevel(level)
        
        # Remove any existing handlers
        for handler in root_logger.handlers[:]:
            root_logger.removeHandler(handler)
        
        # Create terminal handler
        terminal_handler = logging.StreamHandler(sys.stdout)
        terminal_handler.setLevel(level)
        terminal_handler.setFormatter(formatter)
        root_logger.addHandler(terminal_handler)
        
        # Create file handler if file path is provided
        if file is not None:
            file_handler = logging.FileHandler(file)
            file_handler.setLevel(level)
            # File handler uses plain formatter (no colors in files)
            plain_formatter = logging.Formatter(fmt=format, datefmt=datefmt, style=style)
            file_handler.setFormatter(plain_formatter)
            root_logger.addHandler(file_handler)

        # Return a new logger if a name was specified
        if name:
            return logging.getLogger(name)
        
        return root_logger


    @staticmethod
    def arg_parser(parser=None, **kwargs):
        """
        Create an ArgumentParser with logging options, or add options to an existing parser.
        """
        if parser is None:
            parser = ArgumentParser(title="Logging configuration", add_help=False, **kwargs)

        group = parser.add_argument_group(title="Logging configuration")

        group.add_argument('--verbose', '--debug', dest='debug', action='store_true', help="Set the logging level to DEBUG.")
        group.add_argument('--log_level', type=str, choices=LOG_COLORS.keys(), default=LOG_LEVEL_DEFAULT, help="The logging level.")
        group.add_argument('--log_file', type=str, default=LOG_FILE_DEFAULT, help="Optional path to a log file.")

        return parser


class LogColorFormatter(logging.Formatter):
    """
    A logging formatter that adds colors to log messages based on their level.
    """
    def __init__(self, fmt=LOG_FORMAT_DEFAULT, datefmt=LOG_DATEFMT_DEFAULT, style=LOG_STYLE_DEFAULT):
        super().__init__(fmt=fmt, datefmt=datefmt, style=style)

    def format(self, record):
        """Format the log record with colors."""
        # Get the original formatted message
        message = super().format(record)
        
        levelname = record.levelname
        
        # For WARNING, ERROR, and CRITICAL - color the entire message
        '''
        if levelname in ('WARNING', 'ERROR', 'CRITICAL'):
            if levelname in LOG_COLORS:
                return colored(message, LOG_COLORS[levelname])
        '''

        # For DEBUG and INFO - only color the log level portion
        if levelname in LOG_COLORS:
            colored_levelname = colored(f"{levelname}:", LOG_COLORS[levelname])
            message = message.replace(f"{levelname}:", colored_levelname, 1)
        
        # Change the color of the prefix (typically darkened)
        if LOG_COLOR_PREFIX:
            prefix = message.find(levelname)
            
            if prefix > 0:
                message = colored(message[:prefix], LOG_COLOR_PREFIX) + message[prefix:]

        return message


def getLogger(name=None):
    """
    Get a logger instance with the configured settings.

    This is an alias for `logging.getLogger()` so that applications don't need to
    make an additional import in every module just to obtain the logging interface.
    
    Args:
        name (str | None): The name for the logger. If None, returns the root logger.
                          Default is None.
    
    Returns:
        logging.Logger: A logger instance with the configuration applied by config_log()
    
    Example:
        logger = getLogger(__name__)
        logger.info("Application started")
        logger.error("An error occurred")
    """
    return logging.getLogger(name)


__all__ = ['Log', 'LogColorFormatter', 'getLogger', 'LOG_LEVEL_DEFAULT',
           'LOG_FILE_DEFAULT', 'LOG_STYLE_DEFAULT', 'LOG_FORMAT_DEFAULT',
           'LOG_DATEFMT_DEFAULT', 'LOG_COLORS', 'LOG_COLOR_PREFIX']
#!/usr/bin/env python3
"""
Colorized logging utilities with support for terminal and file output.

This module provides a simple interface for configuring Python's logging system
with colored output and optional file logging. It's designed to work seamlessly
with jsonargparse for configuration via CLI, config files, and environment variables.

Example usage:
    from ion.python.utils.logging import config_log, getLogger
    
    # Configure logging with color and optional file output
    config_log(level="DEBUG", file="app.log", datefmt="%y-%m-%d %H:%M:%S")
    
    # Get a logger and use it
    logger = getLogger(__name__)
    logger.info("This appears in both terminal and file")
    logger.debug("Debug message")
"""

import logging
import sys
from termcolor import colored


# Color mapping for log levels
LOG_COLORS = {
    'DEBUG': 'cyan',
    'INFO': 'green',
    'WARNING': 'yellow',
    'ERROR': 'red',
    'CRITICAL': 'magenta',
}


class ColorFormatter(logging.Formatter):
    """
    A logging formatter that adds colors to log messages based on their level.
    """
    
    def __init__(self, fmt=None, datefmt=None, style='%'):
        super().__init__(fmt=fmt, datefmt=datefmt, style=style)
    
    def format(self, record):
        """Format the log record with colors."""
        # Get the original formatted message
        message = super().format(record)
        
        levelname = record.levelname
        
        # For WARNING, ERROR, and CRITICAL - color the entire message
        if levelname in ('WARNING', 'ERROR', 'CRITICAL'):
            if levelname in LOG_COLORS:
                return colored(message, LOG_COLORS[levelname])
        
        # For DEBUG and INFO - only color the log level portion
        if levelname in LOG_COLORS:
            colored_levelname = colored(f"{levelname}:", LOG_COLORS[levelname])
            # Replace the levelname in the message with the colored version
            message = message.replace(f"{levelname}:", colored_levelname, 1)
        
        return message


def config_log(level="INFO", file=None, format="%(levelname)s: %(message)s", datefmt="%y-%m-%d %H:%M:%S"):
    """
    Configure the logging system with colorized output.
    
    This function sets up a root logger with both terminal (and optionally file)
    output. The terminal output will have colored log levels based on severity.
    
    Args:
        level (str): The logging level. One of: DEBUG, INFO, WARNING, ERROR, CRITICAL.
                    Default is "INFO".
        file (str | None): Optional path to a log file. If provided, logs will also
                          be written to this file. Default is None (no file output).
        format (str): The format string for log messages. Default is "%(levelname)s: %(message)s".
        datefmt (str): The date format string. Default is "%y-%m-%d %H:%M:%S".
    
    Example:
        # Configure with default settings (INFO level, terminal only)
        config_log()
        
        # Configure with file output
        config_log(level="DEBUG", file="myapp.log")
        
        # Configure with custom format
        config_log(format="%(asctime)s - %(name)s - %(levelname)s: %(message)s")
    """
    # Convert level string to logging level
    if isinstance(level, str):
        level = level.upper()
        if level not in logging._nameToLevel:
            raise ValueError(f"Invalid log level: {level}. Must be one of: {list(logging._nameToLevel.keys())}")
        level = logging._nameToLevel[level]
    
    # Create formatter with color support
    formatter = ColorFormatter(fmt=format, datefmt=datefmt)
    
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
        plain_formatter = logging.Formatter(fmt=format, datefmt=datefmt)
        file_handler.setFormatter(plain_formatter)
        root_logger.addHandler(file_handler)


def getLogger(name=None):
    """
    Get a logger instance with the configured settings.
    
    Args:
        name (str | None): The name for the logger. If None, returns the root logger.
                          Default is None.
    
    Returns:
        logging.Logger: A logger instance with the configuration applied by config_log().
    
    Example:
        logger = getLogger(__name__)
        logger.info("Application started")
        logger.error("An error occurred")
    """
    return logging.getLogger(name)
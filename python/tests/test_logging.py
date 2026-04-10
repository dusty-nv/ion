#!/usr/bin/env python3
"""
Test script for the logging module.

Run this script from the terminal to test:
    python -m ion.python.tests.test_logging
    python python/tests/test_logging.py

With jsonargparse CLI options:
    python python/tests/test_logging.py --level DEBUG --file /tmp/cli_test.log
    python python/tests/test_logging.py --format "%(asctime)s - %(levelname)s: %(message)s"

With a config file:
    python python/tests/test_logging.py --config config.yaml

With auto mode (runs all automated tests):
    python python/tests/test_logging.py --auto
"""

import os
import sys

from jsonargparse import ArgumentParser

from ion.utils import config_log, getLogger


def run_jsonargparse_test(config):
    """Run jsonargparse-based test with the given configuration."""
    print("\n" + "=" * 60)
    print("Logging Module Test Suite (jsonargparse mode)")
    print("=" * 60)
    
    # Configure logging with the provided config
    config_log(
        level=config.level,
        file=config.file,
        format=config.format,
        datefmt=config.datefmt
    )
    logger = getLogger(__name__)
    
    print(f"\n--- Current Configuration ---")
    print(f"Level: {config.level}")
    print(f"File: {config.file}")
    print(f"Format: {config.format}")
    print(f"Datefmt: {config.datefmt}")
    print(f"----------------------------\n")
    
    # Test different log levels
    logger.debug("This is a DEBUG message")
    logger.info("This is an INFO message")
    logger.warning("This is a WARNING message")
    logger.error("This is an ERROR message")
    logger.critical("This is a CRITICAL message")
    
    # If file output is enabled, show the file contents
    if config.file and os.path.exists(config.file):
        with open(config.file, 'r') as f:
            content = f.read()
        print(f"\n--- File Output ({config.file}) ---")
        print(content)
        print("-" * 40)
    
    print("\n" + "=" * 60)
    print("All tests completed!")
    print("=" * 60)


def run_automated_tests():
    """Run all automated tests."""
    print("\n" + "=" * 60)
    print("Logging Module Test Suite (automated mode)")
    print("=" * 60)
    
    try:
        test_basic_logging()
        test_debug_logging()
        test_file_logging()
        test_custom_format()
        test_jsonargparse_compatibility()
        
        print("\n" + "=" * 60)
        print("All tests completed!")
        print("=" * 60)
        
    except Exception as e:
        print(f"\nTest failed with error: {e}")
        import traceback
        traceback.print_exc()
        sys.exit(1)


def test_basic_logging():
    """Test basic logging to terminal."""
    print("\n=== Test 1: Basic Logging (INFO level) ===")
    
    config_log(level="INFO")
    logger = getLogger(__name__)
    
    logger.debug("This should NOT appear (DEBUG level)")
    logger.info("This should appear (INFO level)")
    logger.warning("This should appear (WARNING level)")
    logger.error("This should appear (ERROR level)")
    logger.critical("This should appear (CRITICAL level)")


def test_debug_logging():
    """Test DEBUG level logging."""
    print("\n=== Test 2: DEBUG Level Logging ===")

    config_log(level="DEBUG")
    logger = getLogger(__name__)
    
    logger.debug("This SHOULD appear (DEBUG level)")
    logger.info("This should appear (INFO level)")


def test_file_logging():
    """Test logging to both terminal and file."""
    print("\n=== Test 3: File Logging (terminal + file) ===")

    log_file = "/tmp/test_logging.log"
    # Clean up any existing test file
    if os.path.exists(log_file):
        os.remove(log_file)
    
    config_log(level="DEBUG", file=log_file)
    logger = getLogger(__name__)
    
    logger.info("This appears in terminal AND file")
    logger.warning("Warning message")
    logger.error("Error message")
    
    # Check if file was created and has content
    if os.path.exists(log_file):
        with open(log_file, 'r') as f:
            content = f.read()
        print(f"File created: {log_file}")
        print(f"File content ({len(content)} bytes):")
        print("-" * 50)
        print(content)
        print("-" * 50)
    else:
        print(f"ERROR: Log file was not created at {log_file}")


def test_custom_format():
    """Test custom log format."""
    print("\n=== Test 4: Custom Format ===")
  
    format_str = "{asctime} - {process} - {name} - {levelname}: {message}"
    config_log(level="INFO", format=format_str)
    logger = getLogger("custom_logger")
    
    logger.info("Testing custom format")


def test_jsonargparse_compatibility():
    """Test that config_log works with jsonargparse-style arguments."""
    print("\n=== Test 5: jsonargparse Compatibility ===")

    # Simulate jsonargparse passing arguments as keyword arguments
    config_log(
        level="WARNING",
        file="/tmp/test_jsonargparse.log",
        format="{asctime} {levelname} - {message}",
        datefmt="%H:%M:%S"
    )
    logger = getLogger(__name__)
    
    logger.debug("This should NOT appear")
    logger.warning("This SHOULD appear (WARNING)")
    logger.error("This SHOULD appear (ERROR)")


def main():
    """Main entry point with jsonargparse configuration."""
    parser = ArgumentParser(description="Test the logging module with jsonargparse")
    
    parser.add_argument('--auto', action='store_true',
                        help='Run automated tests instead of jsonargparse mode')
    parser.add_argument('--config', action='config')

    parser.add_function_arguments(config_log, nested_key='log')

    # Parse arguments from CLI, config files, and environment variables
    config = parser.parse_args()

    # Run automated tests if --auto flag is set
    if config.auto:
        run_automated_tests()
    else:
        run_jsonargparse_test(config.log)


if __name__ == "__main__":
    main()
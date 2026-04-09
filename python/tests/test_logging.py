#!/usr/bin/env python3
"""
Test script for the logging module.

Run this script from the terminal to test:
    python -m ion.python.tests.test_logging
    python python/tests/test_logging.py
"""

import os
import sys

from ion.utils import config_log, getLogger
     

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
  
    format_str = "%(asctime)s - %(name)s - %(levelname)s: %(message)s"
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
        format="%(levelname)s - %(message)s",
        datefmt="%H:%M:%S"
    )
    logger = getLogger(__name__)
    
    logger.debug("This should NOT appear")
    logger.warning("This SHOULD appear (WARNING)")
    logger.error("This SHOULD appear (ERROR)")


def main():
    """Run all tests."""
    print("=" * 60)
    print("Logging Module Test Suite")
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


if __name__ == "__main__":
    main()
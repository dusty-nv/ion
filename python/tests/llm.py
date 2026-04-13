#!/usr/bin/env python3
from jsonargparse import ArgumentParser
from ion.models import ChatModel

from termcolor import colored
from textwrap import dedent

DEFAULT_PROMPT = dedent("""\
    Please write a Python function that loads an image from disk, 
    rotates it 90 degrees counterclockwise, and saves it with the 
    suffix '-rotated' using the same encoding and file extension.
""")


def main():
    parser = ArgumentParser(description="Prompt a chat model")
    
    parser.add_argument('--config', action='config')
    parser.add_argument('--prompt', type=str, default=DEFAULT_PROMPT)

    parser.add_class_arguments(ChatModel, nested_key='model')

    config = parser.parse_args()
    model = ChatModel(**config.model)

    print(f"\nModel Configuration:\n\n{model}\n")
    print(f"\n{colored(config.prompt, 'green')}\n")

    response = model(config.prompt)

    #print(response.content)


if __name__ == "__main__":
    main()
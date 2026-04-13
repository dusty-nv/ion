#!/usr/bin/env python3
from jsonargparse import ArgumentParser
from termcolor import colored

from ion.models import ChatModel


DEFAULT_IMAGE = "https://ofasys-multimodal-wlcb-3-toshanghai.oss-accelerate.aliyuncs.com/wpf272043/keepme/image/receipt.png"
DEFAULT_PROMPT = "Read all the text in the image."


def main():
    parser = ArgumentParser(description="Prompt a chat model")

    parser.add_argument('--config', action='config')
    parser.add_argument('--image', type=str, default=DEFAULT_IMAGE)
    parser.add_argument('--prompt', type=str, default=DEFAULT_PROMPT)

    parser.add_class_arguments(ChatModel, nested_key='model')

    config = parser.parse_args()    
    model = ChatModel(**config.model)

    print(f"\nModel Configuration:\n\n{model}\n")
    print(f"\n{colored(config.prompt, 'green')}\n")

    response = model([config.image, config.prompt])

    print(response.content)


if __name__ == "__main__":
    main()
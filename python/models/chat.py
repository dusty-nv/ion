import openai
import copy
import pprint
import os

from ion.utils import load_config, is_config


MessageType = str | dict | list[dict | str]


class ChatModel:
    """
    Configure LLM chat.completion session and message history
    """
    def __init__(self, name: str=None, base_url: str=None, api_key: str=None,
                 temperature: float=None, top_p: float=None,
                 frequency_penalty: float=None, stop: list[str]=None, 
                 max_completion_tokens: int=None, reasoning_effort: str=None,
                 tools: str | list[dict]=None, tool_choice: str | dict=None, 
                 parallel_tool_calls: bool=None, response_format: str | dict=None,
                 extra_body: dict=None, extra_headers: dict=None, 
                 messages: MessageType=None, default_messages: MessageType=None, 
                 **kwargs):

        self.name = name
        self.base_url = base_url
        self.api_key = api_key
        self.temperature = temperature
        self.top_p = top_p
        self.frequency_penalty = frequency_penalty
        self.stop = stop
        self.max_completion_tokens = max_completion_tokens
        self.reasoning_effort = reasoning_effort
        self.tools = tools
        self.tool_choice = tool_choice
        self.parallel_tool_calls = parallel_tool_calls
        self.response_format = response_format
        self.extra_body = extra_body
        self.extra_headers = extra_headers
        self.kwargs = kwargs

        # check environment variables for required settings
        if not self.base_url:
            self.base_url = os.environ.get('OPENAI_API_BASE')

        if not self.base_url:
            raise ValueError(f"ChatModel needs either the base_url argument or $OPENAI_API_BASE environment variable to be set")

        if not self.api_key:
            self.api_key = os.environ.get('OPENAI_API_KEY')

        if not self.api_key:
            raise ValueError(f"ChatModel needs either the api_key argument or $OPENAI_API_KEY environment variable to be set")

        if not self.name:
            self.name = os.environ.get('OPENAI_API_MODEL')

        if not self.name:
            raise ValueError(f"ChatModel needs either the name argument or $OPENAI_API_MODEL environment variable set")

        # create client interface to the endpoint
        self.client = openai.OpenAI(base_url=self.base_url, api_key=self.api_key)

        # load the default message state
        self.default_messages = self.load_messages(default_messages)
        self.messages = self.load_messages(messages)

        if not self.messages and self.default_messages:
            self.reset_messages()

        # load structured output schema
        if is_config(self.response_format):
            self.response_format = load_config(self.response_format)

        
    def query(self, messages: MessageType=None, role='user', store: bool=True, response_type='message', **kwargs):
        """ 
        Request a reply from the model after adding the given message(s) to the chat history. 
        """
        kwargs = self.get_config(header=False, messages=False) | kwargs
        messages = self.messages + self.format_messages(messages, role=role)
        response = self.client.chat.completions.create(messages=messages, **kwargs)

        if store:
            reply = { k:v for k,v in dict(response.choices[0].message).items() if v is not None }
            self.messages = messages + [reply]
            
        return self.parse_response(response, response_type=response_type)


    def __call__(self, messages: MessageType=None, **kwargs):
        """
        Alias for query() that submits a message to the model and returns the response.
        """
        return self.query(messages=messages, **kwargs)


    def __str__(self):
        """
        Return a string containing the model's configuration.
        """
        config = self.get_config()
        config['api_key'] = '*' * min(len(config['api_key']), 45)
        return f"{pprint.pformat(config, indent=2, sort_dicts=False)}"


    def get_config(self, header=True, params=True, messages=True ):
        """
        Return a dict containing the model settings and state.
        """
        if header:
            config = {'base_url': self.base_url, 'api_key': self.api_key}
        else:
            config = {}

        config['model'] = self.name

        if self.temperature is not None:
            config['temperature'] = self.temperature

        if self.top_p is not None:
            config['top_p'] = self.top_p

        if self.frequency_penalty is not None:
            config['frequency_penalty'] = self.frequency_penalty

        if self.max_completion_tokens is not None:
            config['max_completion_tokens'] = self.max_completion_tokens

        if self.stop:
            config['stop'] = self.stop

        if self.reasoning_effort:
            config['reasoning_effort'] = self.reasoning_effort

        if self.tools:
            config['tools'] = self.tools

        if self.tool_choice:
            config['tool_choice'] = self.tool_choice

        if self.parallel_tool_calls is not None:
            config['parallel_tool_calls'] = self.parallel_tool_calls

        if self.response_format:
            config['response_format'] = self.response_format

        if self.extra_body:
            config['extra_body'] = self.extra_body

        if self.extra_headers:
            config['extra_headers'] = self.extra_headers

        for k,v in self.kwargs.items():
            if v is not None:
                config[k] = v

        if messages:
            if self.default_messages:
                config['default_messages'] = self.default_messages
            
            if self.messages:
                config['messages'] = self.messages

        return config


    def parse_response(self, response, response_type='message'):
        """
        Parse a chat.completion response and return the desired portions.
        """
        if response_type == 'completion':
            return response
        elif response_type == 'choice':
            return response.choices[0]
        elif response_type == 'message':
            return response.choices[0].message
        elif response_type == 'content':
            return response.choices[0].message.content
        else:
            raise ValueError(f"ChatModel.parse_response() got unexpected value response_type='{return_as}' (accepted values are:  completion, choice, message, content)")


    def format_messages(self, messages: MessageType, role='user'):
        """
        Assure that messages have the correct object structure,
        and encode inline media like images.  Returns list[dict]
        with keys in each dict for 'role' and 'content'.
        """
        if messages is None:
            return []
        elif isinstance(messages, (str, dict)):
            messages = [messages]
        elif not isinstance(messages, list):
            raise ValueError(f"ChatModel.format_messages() expected messages of type str, list, or dict (was {type(messages)})")
        
        for idx, message in enumerate(messages):
            if isinstance(message, str):
                message = {'role': role, 'content': message}
                messages[idx] = message

            if not isinstance(message, dict):
                raise ValueError(f"Unknown message type {type(message)} {message}")

        return messages


    def load_messages(self, messages: MessageType, role='user'):
        """
        Load one or more messages from a config file or list.
        """
        if isinstance(messages, str) and is_config(messages):
            messages = load_config(messages)
 
        return self.format_messages(messages, role=role)


    def reset_messages(self):
        """
        Reset the message history back to the defaults.
        """
        self.messages = copy.deepcopy(self.default_messages)
"""
Modular webserver and REST API host for local web development and site building.
"""
import os
import sys
import uvicorn

from fastapi import FastAPI, APIRouter
from fastapi.staticfiles import StaticFiles
from http.server import ThreadingHTTPServer, SimpleHTTPRequestHandler
from ion import logging, pformat
from enum import Enum


class Webserver:
    """
    Configure web hosting environment and instantiate local webserver.
    In STATIC mode, a simple http.server mounts static web content.
    In DYNAMIC mode, a dynamic FastAPI webapp + Unicorn serves endpoint routes.
    See the ion.web.auth module for configuring gated login credentials.
    """
    class Mode(str, Enum):
        off = 'off'         # disable webserver
        static = 'static'   # simple http.server
        dynamic = 'dynamic' # FastAPI / uvicorn

    OFF = Mode.off
    STATIC = Mode.static
    DYNAMIC = Mode.dynamic

    def __init__(self, mode: Mode=Mode.off, host: str='127.0.0.1', port: int=8000,
                 mounts: dict = {}, routes: list = [], **kwargs):
        """
        Configure a webserver environment for serving static web content with http.server
        or a dynamic webapp with FastAPI + uvicorn and user-defined routes & endpoints.

        Args:
            mode: Use 'off' to disable, 'static' for file serving, or 'dynamic' for webapps.
            host: Network host address to bind.
            port: Network host port to bind.
            mounts: Mounted directories from web route -> host path mappings.
            routes: API request endpoint routers.
        """
        self.mode = mode
        self.host = host
        self.port = port
        self.mounts = mounts

        # dynamic webapp instance
        if self.mode == Webserver.DYNAMIC:
            self.app = FastAPI()
            
            for router in routes.values():
                app.include_router(router)

            for k,v in mounts.items():
                app.mount(k, StaticFiles(directory=v, html=True))

            # https://stackoverflow.com/a/77007723
            self.log = logging.getLogger('uvicorn.error')
        else:
            self.log = logging.getLogger('ion.web.server')  
                        
        self.log.info(f"Server configuration:\n\n{str(self)}\n")

    def run(self, **kwargs):
        """ 
        Start http.server or uvicorn WSGI instance depending on mode.
        Any kwargs are passed to `uvicorn.run()` or `http.server`
        """
        host = kwargs.pop('host', self.host)
        port = kwargs.pop('port', self.port)

        if self.mode == Webserver.STATIC:
            dir = self.mounts.setdefault('/', os.getcwd())
            log = self.log

            class HTTPRequestHandler(SimpleHTTPRequestHandler):
                def __init__(self, *args, **kwargs):
                    super().__init__(*args, directory=dir, **kwargs)

                def log_message(self, format, *args):
                    msg = f"{self.client_address[0]}:{self.client_address[1]} – {(format % args).translate(self._control_char_table)}"
                    if getattr(self, '_log_is_error', False): log.error(msg)
                    else: log.info(msg)

            httpd = ThreadingHTTPServer((host, port), HTTPRequestHandler, **kwargs)
            log.info(f"Serving {dir} @ http://{host}:{port}")
            httpd.serve_forever()
            
        elif self.mode == Webserver.DYNAMIC:
            uvicorn.run(app, host=host, port=port, **kwargs)

    @staticmethod
    def auto_instance(modules=['uvicorn'], **kwargs):
        """
        Automatically initialize a FastAPI app if launched by one of
        the specified modules (or any module if `modules=None`), then
        returning a `(webserver, app)` tuple that uvicorn can run.
        """
        if modules:
            try: mod = os.path.basename(sys.modules['__main__'].__file__) 
            except: return None, None
            if mod not in modules: return None, None

        instance = WebServer(**kwargs)
        return instance, instance.app 

    def __str__(self):
        """
        Generate string representation of builder configuration state.
        """
        return pformat(dict(mode=self.mode, host=self.host, 
                            port=self.port, mounts = self.mounts))


# app global (only start from uvicorn)
webserver, app = Webserver.auto_instance()


if __name__ == '__main__':
    if webserver is None:
        webserver, app = Webserver.auto_instance(None)
        webserver.run()
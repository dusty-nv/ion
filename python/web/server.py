"""
FastAPI + uvicorn server for local web development and site building.

    uvicorn ion.web:app --reload
    python -m ion.web.server

See the auth & bundler modules for configuring login test credentials, 
configuring mounted directories, and defining additional endpoint routes.
"""
import os
import sys
import uvicorn

from fastapi import FastAPI
from fastapi.staticfiles import StaticFiles
from jsonargparse import ArgumentParser

from ion import logging, pformat
from ion.web import SiteBuilder


class Webserver:
    """
    Configure web hosting environment and create server application.
    """
    def __init__(self, mounts={}, routers=[], builder=True, watch=True, **kwargs):
        """
        Initialize a FastAPI app instance – adding routes, endpoints, and mounted
        directories that are defined.  By default the SiteBuilder will bundle and
        distribute the served contents, and watch for modifications to recompile.
        """
        self.app = FastAPI()
        self.log = logging.getLogger('uvicorn.error')  # https://stackoverflow.com/a/77007723

        # include subrouters
        for router in site_routers.values():
            app.include_router(router)

        # setup mounts containing data and static files
        for k,v in mounts.items():
            app.mount(k, StaticFiles(directory=v, html=True))

        # dump configured server environment
        log.info(f"Server configuration:\n\n{pformat(dict(mounts=mounts))}\n")

        # start the site bundler
        if builder:
            self.builder = SiteBuilder(**kwargs)
            if watch: builder.watch_async()
        else:
            self.builder = False

    def run_uvicorn(self, **kwargs):
        """ 
        Start uvicorn WSGI instance serving the FastAPI app endpoints. 
        Note that this function does not return until termination.

        Any kwargs are passed to `uvicorn.run()`, and by default
        the host address is set to `127.0.0.1:8000`.
        """
        kwargs.setdefault('host', '127.0.0.1')
        kwargs.setdefault('port', 8000)

        uvicorn.run(app, host='127.0.0.1', port=8000)

    @staticmethod
    def auto_instance(modules=['uvicorn'], **kwargs):
        """
        Automatically initialize a Webserver app if launched by one of
        the specified modules (or any module if `modules=None`), then
        returning a `(webserver, app)` tuple that uvicorn/ect can run.
        """
        if modules:
            try: mod = os.path.basename(sys.modules['__main__'].__file__) 
            except: return None, None
            if mod not in modules: return None, None

        instance = WebServer(**kwargs)
        return instance, instance.app 

    @staticmethod
    def arg_parser(parser=None, **kwargs):
        """
        Construct command-line arguments that get used by `ion.web` entrypoint,
        or by other modules that want to add these options to their CLI parsers.
        """
        if parser is None:
            parser = ArgumentParser(description="Run uvicorn webserver", **kwargs)
            parser.add_argument('--host', type=str, default='127.0.0.1')
            parser.add_argument('--port', type=int, default=8000)

        return parser

    @staticmethod
    def main(args):
        """
        Launch the server from CLI arguments populated by above.
        This function does not return until process termination.
        """
        server = Webserver()
        server.run_uvicorn(**args)


# app global (only start from uvicorn)
webserver, app = Webserver.auto_instance()


if __name__ == '__main__':
    if webserver is None:
        webserver, app = Webserver.auto_instance(None)
        webserver.run_uvicorn()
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

from ion import logging, pformat
from ion.web import SiteBundler


def create_server(mounts={}):
    """
    Configure the environment and create server application
    """
    app = FastAPI()
    log = logging.getLogger('uvicorn.error')  # https://stackoverflow.com/a/77007723

    # include subrouters
    for router in site_routers.values():
        app.include_router(router)

    # setup mounts containing data and static files
    for k,v in mounts.items():
        app.mount(k, StaticFiles(directory=v, html=True))

    # dump configured server environment
    log.info(f"Server configuration:\n\n{pformat(dict(mounts=mounts))}\n")

    # start the site bundler
    bundler = SiteBundler()
    bundler.watch_async()

    return app


# app global (only start from uvicorn)
try: mod = os.path.basename(sys.modules['__main__'].__file__) 
except: mod = None
finally: app = create_server() if mod == 'uvicorn' else None


if __name__ == '__main__':
    uvicorn.run(app, host='127.0.0.1', port=8000)
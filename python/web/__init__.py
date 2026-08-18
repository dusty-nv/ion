from .bundler import SiteBundler
from . import auth

# import & add endpoint routes
site_routers = {
    'auth': auth.router,
}

from . import server
from .server import app

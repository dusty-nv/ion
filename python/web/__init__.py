from .url import *
from .svg import *
from .graph import *
from .markdown import *
from .builder import SiteBuilder
#from . import graph as Graph
from . import auth

# import & add endpoint routes
site_routers = {
    'auth': auth.router,
}

from . import server
from .server import Webserver, app

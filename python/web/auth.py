"""
Module that handles login requests, authentication, issuing JWT tokens.
A route is defined below in the server configuration for the /api/auth
endpoint, along with various environment variables used for development.
"""
import os
import secrets

from jose import jwt
from ion import logging, pformat
from datetime import datetime, timedelta

from fastapi import APIRouter, Request, Depends
from fastapi.responses import JSONResponse, RedirectResponse
from fastapi.security import OAuth2PasswordRequestForm


###################################################################
#
# User auth settings for restricted services and admin panels,
# configured upon server startup by these environment variables:
#
#   > AUTH_USER – sets a default login username
#   > AUTH_PASS – sets a default login password
#   > AUTH_SIGNER – encryption used for token signing
#   > AUTH_COOKIE – key name of client token cookie
#   > AUTH_SECRET – by default, a random sequence
#   > AUTH_EXPIRE – reauthenticate after N minutes
#
# Secure user credentials should be stored in a production database
# with password hashing. For more info about JWT token auth, see:
#
#  https://fastapi.tiangolo.com/tutorial/security/oauth2-jwt
#
###################################################################
auth_db = [(os.environ.get('AUTH_USER'), os.environ.get('AUTH_PASS'))]
auth_signer = os.environ.get('AUTH_SIGNER', 'HS256')
auth_cookie = os.environ.get('AUTH_COOKIE', 'access_token')
auth_secret = os.environ.get('AUTH_SECRET', secrets.token_urlsafe(64))
auth_expire = os.environ.get('AUTH_EXPIRE', 15) 


# site route for /api/auth service 🡪 auth_login()
# this route automatically gets added to the server
router = APIRouter(prefix='/api/auth', tags=['auth'])
logger = logging.getLogger('uvicorn.error')


def auth_validate_user(username: str, password: str=None):
    """
    Check the given username/password against the login database,
    returning True if the credentials match or False otherwise.
    """
    for login in auth_db:
        if not login[0] or not login[1]:
            continue

        if username == login[0]:
            if password is None or password == login[1]:
                return True
            else:
                return False
                
    return False


def auth_current_user(request: Request):
    """
    Decode the current username from the JWT token in the request header,
    either in the cookies from a browser or "Authorization: Bearer" header.
    Returns the username or issues a redirect to the login page on errors.
    """
    try:
        # handle both "Authorization: Bearer <token>" headers from API requests
        # and "cookie: access_token=<token>" headers from browser requests
        auth = request.headers.get('Authorization', None)
        cookie = request.headers.get('cookie', None)

        if cookie and cookie.startswith(auth_cookie):
            cookie = cookie.split('=')
            if len(cookie) != 2:
                raise Exception(f"AUTH request had misformatted {auth_cookie} cookie")
            token = cookie[1]
        elif auth:
            auth = auth.strip()
            if not auth.lower().startswith('bearer'):
                raise Exception(f"AUTH request did not include Bearer prefix in Authorization header")
            auth = auth.split(' ')  
            if len(auth) != 2:
                raise Exception(f"AUTH request had misformatted Authorization header")
            token = auth[1]
        else:
            raise Exception(f"AUTH request had neither 'Authorization: Bearer' or cookie headers")

        username = jwt.decode(token, auth_secret, algorithms=[auth_signer])["sub"]

        if not auth_validate_user(username):
            raise Exception(f"AUTH request token was for an invalid user")

        return username

    except Exception as err:
        logger.warning(f"AUTH exception during {request.url.path} request from {request.client.host} ⤵\n\nException: ({err})\n\n{pformat(dict(request.headers))}\n")
        resp = RedirectResponse(url="/login.html", status_code=303)
        resp.delete_cookie(auth_cookie, path="/")  # include domain/path if you set them when creating cookie
        return resp 


@router.post("/token")
async def auth_login(request: Request, form: OAuth2PasswordRequestForm = Depends()):
    """
    API endpoint that handles login attempts and issues JWT tokens upon successful
    authentication, either via a cookie for browser request or JSON response for APIs.
    """
    logger.info(f"AUTH {request.url.path} request from {request.client.host}")

    # authenticate 
    if not auth_validate_user(form.username, form.password):
        raise HTTPException(401)

    # generate token
    token = jwt.encode({
        "sub": form.username, 
        "exp": datetime.utcnow() + timedelta(minutes=auth_expire)
    }, auth_secret, algorithm=auth_signer)
    

    # browser form POSTs usually accept HTML
    is_browser = (
        "text/html" in request.headers.get("accept", "") or 
        "application/x-www-form-urlencoded" in request.headers.get("content-type", "")
    )

    if is_browser:
        resp = RedirectResponse(url="/admin", status_code=303)
        resp.set_cookie(
            key=auth_cookie,
            value=token,
            httponly=True,
            secure=True,      # ensure HTTPS in production
            samesite="lax",
            path="/",
            max_age=auth_expire * 60
        )
        return resp

    # API client: return JSON token
    return JSONResponse({auth_cookie: token, "token_type": "bearer"})

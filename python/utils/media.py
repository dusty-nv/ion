""" MIME content types for multimedia streaming """
import os
import base64
import requests


"""
Lookup of common MIME content types based on file extension
"""
MIME_TYPES = {
    # Images
    '.jpg': 'image/jpeg',
    '.jpeg': 'image/jpeg',
    '.png': 'image/png',
    '.bmp': 'image/bmp',
    '.gif': 'image/gif',
    '.tif': 'image/tiff',
    '.tiff': 'image/tiff',
    '.webp': 'image/webp',

    # Video
    '.h264': 'video/H264',
    '.h265': 'video/H265',
    '.mp4': 'video/mp4',
    '.mkv': 'video/matroska',
    '.avi': 'video/x-msvideo',
    '.mov': 'video/quicktime',
    
    # Audio
    '.aac': 'audio/AAC',
    '.flac': 'audio/flac',
    '.mp3': 'audio/mpeg',
    '.ogg': 'audio/ogg',
    '.wav': 'audio/wav',

    # Text
    '.txt': 'text/plain',
    '.csv': 'text/csv',
    '.css': 'text/css',
    '.html': 'text/html',
    '.js': 'text/javascript',
    '.md': 'text/markdown',
    
    # Application
    '.pdf': 'application/pdf',
    '.xml': 'application/xml',
    '.json': 'application/json',
    '.bin': 'application/octet-stream',
    '.zip': 'application/zip',
    '.tar': 'application/x-tar',
    '.gz': 'application/gzip'
}


def parse_media_type(url: str, default="") -> str:
    """
    Returns the MIME media content type of the resource that the URL refers to.
    It will be inferred from the extension, otherwise the default is returned.
    Example types:  text/plain, image/jpg, video/mp4, audio/aac
    """
    url = url.strip()
    ext = os.path.splitext(url.lower())[1]

    if ' ' in url or not ext:
        return default

    return MIME_TYPES.get(ext, default)


def embed_media_url(url: str, download: bool=False) -> str:
    """
    Embed local files referred to by URLs as inline data with base64 encoding.
    If download=True, remote files will also be fetched and then inlined.
    If the content type was unrecognized, the original URL will be returned. 
    """
    media_type = parse_media_type(url)
    
    if not media_type:
        return url

    url = url.strip()

    # support http:// and https:// prefixes, along with local paths
    # and absolute file:// prefixed with arbitrary number of slashes
    if url.startswith('http'):
        if not download:
            return url
        else:
            content = requests.get(url).content
    else:
        if url.startswith('file:/'):
            url = '/' + url.removeprefix('file:/').strip('/')

        with open(url, "rb") as f:
            content = f.read()

    content = base64.b64encode(content).decode('utf-8')
    return f"data:{media_type};base64," + content


__all__ = ['MIME_TYPES', 'parse_media_type', 'embed_media_url']
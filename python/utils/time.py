""" Date/time conversions & formatting """
import pytimeparse
import dateutil
import tzlocal
import pytz

import time as pytime
import datetime as dt


def now(tz=dt.timezone.utc) -> dt.datetime:
    """
    Get the current date/time (in UTC by default)
    """
    return dt.datetime.now(tz=tz)

def today(time: dt.time | str = None) -> dt.datetime:
    """
    Get the current date at the given time, by replacing
    whatever time it currently is with the time provided.
    """ 
    date = now()

    if time is None:
        return date

    return with_time(date, time)

def tomorrow(time: dt.time | str = None) -> dt.datetime:
    """
    Get tomorrow's date at the specified time, unless the time
    is not provided (in which case return exactly 24h from now)
    """ 
    return today(time) + dt.timedelta(days=1)

def timestamp() -> float:
    """
    Return the current date/time in seconds (since 1970)
    """
    return dt.datetime.now(dt.timezone.utc).timestamp()

def localize(datetime: dt.datetime, tz: dt.timezone | str = None) -> dt.datetime:
    """
    Change the timezone of the given time to the one specified,
    or by default change it to the local timezone.
    """
    if tz is None:
        tz = local_tz()
    elif isinstance(tz, str):
        tz = pytz.timezone(tz)

    #return tz.localize(datetime)
    return datetime.astimezone(tz)

def local_tz() -> dt.timezone:
    """
    Return the local timezone (as per the system settings)
    """
    return tzlocal.get_localzone()

def parse(datetime: str) -> dt.datetime:
    """
    Parse a variety of string formats into date/time
    """
    return dateutil.parser.parse(datetime)

def parse_time(time: str) -> dt.time:
    """
    Parse time strings with no date component (ex: '1pm', '18:30:00 UTC')
    """
    return dateutil.parser.parse(time).timetz()

def parse_delta(time: str) -> dt.timedelta:
    """
    Parse time intervals (ex: '1h30m', '1 day', '4:15')
    """
    return dt.timedelta(seconds=pytimeparse.parse(time))

def format(obj: dt.datetime | dt.time | int, fmt: str = None, tz: dt.timezone | str = None):
    """
    Generic time/date formatting, localized to the given timezone.
    """
    if isinstance(obj, (int,float)):
        if not fmt:
            fmt = '%Y-%m-%d %H:%M:%S.%f'
        if isinstance(obj, int):
            obj = obj / 1000.0
        t = localize(dt.datetime.fromtimestamp(obj, tz=dt.timezone.utc), tz)
        return t.strftime(fmt) #+ f".{t.microsecond // 1000:03d}"
    elif isinstance(obj, dt.datetime):
        if not fmt:
            fmt = '%Y-%m-%d %H:%M:%S %Z'
        return obj.strftime(fmt)
    elif isinstance(obj, dt.time):
        if not fmt:
            fmt = '%H:%M%p %Z'
        return obj.strftime(fmt)
    else:
        raise ValueError(f"time.format() object must be datetime or time (was '{type(obj)}')")

def next_timestamp(time: str | dt.time, delta: str | float | dt.timedelta) -> float:
    """
    Alias for next_interval() but returning the timestamp.
    """
    return next_interval(time, delta).timestamp()

def next_interval(time: str | dt.time, delta: str | float | dt.timedelta) -> dt.datetime:
    """
    Find the next date at the specified time occuring at some
    future interval from now (e.g. 2 days from now at 1pm)
    """
    if isinstance(time, str):
        time = parse_time(time)

    if isinstance(delta, str):
        delta = parse_timedelta(delta)
    elif isinstance(delta, (float, int)):
        delta = dt.timedelta(seconds=delta)

    c = now()
    n = with_time(c, time=time)

    if c < n:
        return n

    return n + delta

def with_time(date: dt.datetime, time: dt.time | str = None) -> dt.datetime:
    """
    Return the given date at the specified time, replacing the
    time components from the original date with those provided.
    """
    if isinstance(time, str):
        time = parse_time(time)

    return dt.datetime(
        year=date.year, month=date.month, day=date.day,
        hour=time.hour, second=time.second, microsecond=time.microsecond,
        tzinfo=time.tzinfo, fold=time.fold
    )

def sleep(seconds: float):
    """
    Sleep the current thread for the given number of seconds.
    """
    pytime.sleep(seconds)
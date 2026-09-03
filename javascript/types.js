/////////////////////////////////////////////////////////////////////
// Type checking & casting functions
/////////////////////////////////////////////////////////////////////
function exists(x) {
  return (x !== null && x !== undefined);
}

function len(x) {
  if( !exists(x) )
    return 0;
  if( is_list(x) || is_string(x) )
    return x.length;
  else
    return Object.keys(x).length;
}

function nonempty(x, key) {
  if( !exists(x) )
    return false;

  if( exists(key) ) { // key is optional
    if( key in x && exists(x[key]) )
      x = x[key];
    else
      return false;
  }
  
  if( is_number(x) || is_bool(x) )
    return true;
  else
    return len(x) > 0;
}

function is_empty(x, key) {
  return !nonempty(x, key);
}

function is_string(x) {
  if( typeof x === 'string' || x instanceof String )
    return true;
  else
    return false;
}

function is_bool(x) {
  return typeof x === 'boolean';
}

function is_number(x) {
  return typeof x === 'number';
}

function is_dict(x) {
  return exists(x) && (x.constructor == Object);
}

function is_list(x) {
  return Array.isArray(x);
}

function is_value(x) {
  return exists(x) && (is_string(x) || is_number(x) || is_bool(x));
}

function is_url(x) {
  return nonempty(x) && (x.startsWith('http') || x.startsWith('www'));
}

function is_function(x) {
  return (x instanceof Function);
}

function is_promise(x) {
  return exists(x) && (
    (x instanceof Promise) ||
    (x.then && typeof x.then === 'function')
  );
}

function as_element(x) {
  if( !exists(x) )
    return x;

  if( is_string(x) ) {
    let el = document.getElementById(x);

    if( exists(el) )
      return el;

    el = document.querySelector(x);
    
    if( exists(el) )
      return el;

    console.warn(`Could not find element '${el}'`);
    return null;
  }

  return x;
}

function type_string(x) {
  if( is_string(x) )
    return 'string';
  else if( is_dict(x) )
    return 'dict';
  else if( is_list(x) )
    return 'list';
  else if( is_bool(x) )
    return 'bool';
  else if( is_number(x) )
    return 'number';
  else if( is_function(x) )
    return 'function';
  else
    return typeof x;
}

function includes_any(x, y) {
  for( const val of y ) {
    if( x.includes(val) )
      return true;
  }
  return false;
}

function dict_keys(x) {
  return is_dict(x) ? Object.keys(x) : [];
}

/*
 * Recursively deep clone an object (sharing unserializable objects like functions) 
 * This is used to work around errors you get errors using structuredClone()
 */
function deep_copy(obj) {
  /*try {
    return structuredClone(obj);
  } catch (error) {*/
    //let clone = obj.getClass().getDeclaredConstructor().newInstance();

  if( is_list(obj) )
    var clone = [];
  else if( is_dict(obj) )
    var clone = {};
  else
    return obj;  
  
  for( const k in obj ) {
    if( is_string(k) && k === 'db' )
      clone[k] = obj[k];
    else
      clone[k] = deep_copy(obj[k]);  
  }

  return clone;
}

/*
 * Merge and deduplicate two lists (https://stackoverflow.com/a/1584377)
 * 
 *   merge_lists(['a', 'b', 'c'], ['c', 'x', 'd']);
 * 
 *   merge_lists(
 *      [{id: 1}, {id: 2}], [{id: 2}, {id: 3}], 
 *      (a, b) => a.id === b.id
 *   );
 */
function merge_lists(a, b, predicate = (a, b) => a === b) {
  const c = [...a]; // copy to avoid side effects

  // add all items from B to copy C if they're not already present
  b.forEach(
    (bItem) => (c.some((cItem) => predicate(bItem, cItem)) ? null : c.push(bItem))
  );

  return c;
}
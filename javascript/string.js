/////////////////////////////////////////////////////////////////////
// String manipulation functions
/////////////////////////////////////////////////////////////////////

/*
 * Capitalize the first character of string
 */
function capitalize(str) {
    if( len(str) <= 2 )
      return str.toUpperCase();

    return str.charAt(0).toUpperCase() + str.slice(1)
}

/*
 * Capitalize the first letter of each word in a string
 */
function toTitleCase(str) {
    return str.replace(/\w\S*/g, function(txt){
        return txt.charAt(0).toUpperCase() + txt.substr(1).toLowerCase();
    });
};

/*
 * Perform substitutions on unsafe characters
 */
function escapeHTML(unsafe) {
    return unsafe
        .replaceAll('&', '&amp;')
        .replaceAll('<', '&lt;')
        .replaceAll('>', '&gt;')
        .replaceAll('"', '&quot;')
        .replaceAll("'", '&#039;')
        .replaceAll('\n', '<br/>');
}

/*
 * Insert line breaks when a string gets too long
 * (this is setup for multi-line shell commands)
 */
function wrapLines({text, delim=' -', newline=' \\\n', indent=2, max_length=20}) 
{
    if( is_empty(text) ) {
      if( arguments.length > 0 && is_string(arguments[0]) )
        text = arguments[0];
      else
        return '';
    }

    const split = text.split(delim);
    let lines = [''];
    indent = (indent > 0) ? ' '.repeat(indent) : '';

    for( const i in split ) {
      const next = (i > 0 ? delim : '') + split[i];
      const last = lines.length - 1;

      if( i > 0 && lines[last].length + next.length >= max_length )
        lines.push(next);
      else
        lines[last] += next;
    }

    if( lines[0].length == 0 )
      lines.shift(); // remove leading empty element

    for( const i in lines ) {
      lines[i] = (i > 0 ? indent : '') + 
        lines[i].trim().replaceAll('  ', ' ');
    }

    return lines.join(newline).replace('^^^', ' ');
}
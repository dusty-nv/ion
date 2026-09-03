/**
 * Wrapper to create single HTML node from string (https://stackoverflow.com/a/35385518)
 * The node will optionally be added to the DOM if a parent element is specified.
 * 
 *   document.body.appendChild( htmlToNode(`<p>Hello World</p>`) );
 *   const element = htmlToNode(`<p>Hello World</p>`, document.body);
 *       
 * @param {String} HTML representing a single node (which might be an Element, a text node, or a comment).
 * @param {Node} Parent element that this new node will be added to as a child (optional)
 * @return {Node} The Node that was created from the HTML string.
 */
function htmlToNode(html, parent=null) 
{
    const template = document.createElement('template');

    if( is_string(html) )
      template.innerHTML = html.trim();
    else
      template.content.appendChild(html);

    const nNodes = template.content.childNodes.length;
    const child = template.content.firstChild;

    if (nNodes !== 1) {
        throw new Error(
            `html parameter must represent a single node; got ${nNodes}. ` +
            'Note that leading or trailing spaces around an element in your ' +
            'HTML, like " <img/> ", get parsed as text nodes neighbouring ' +
            'the element; call .trim() on your input to avoid this.'
        );
    }

    if( exists(parent) )
      as_element(parent).appendChild(child);
    
    return child;
}


/**
 * Parse HTML from string and return list of nodes.  This is similar to the `htmlToNode()`
 * function above, except that it accepts any number of nodes, and returns a list.
 * 
 * @param {String} HTML representing any number of sibling nodes
 * @param {Node} Parent element these new nodes will be added to as a children (optional)
 * @return {NodeList} List of Nodes that were created from the HTML string.
 */
function htmlToNodes(html, parent=null) 
{
    const template = document.createElement('template');

    if( is_string(html) )
      template.innerHTML = html.trim();
    else
      template.content.appendChild(html);

    // was having issues loading jQuery from modules and resolving exports
    // but this was a good thread:  https://stackoverflow.com/a/36343307
    // this was a good one for CSS: https://stackoverflow.com/a/40933978

    /*for( const child of template.content.childNodes ) {
      child.onreadystatechange = (evt) => {console.log('SCRIPT ON READY', html, evt);};
      child.onload = (evt) => {console.log('SCRIPT ON LOAD', html, evt);};
    }*/

    if( exists(parent) ) {
      for( const child of template.content.childNodes )
        parent.appendChild(child); //parent.insertBefore(child, parent.firstChild);
    }

    return template.content.childNodes;
}


/**
 * Generate a human-readable descriptor string of a node, gathered from 
 * various element attributes such as its tag, classes, ID, ect.
 */
function nodeToText(node) 
{
    if( !node || node.nodeType !== Node.ELEMENT_NODE ) 
      return String(node);

    const tag = node.tagName.toLowerCase();
    const id = node.id ? `#${node.id}` : '';
    const classes = node.classList.length ? `.${[...node.classList].join('.')}` : '';

    return `${tag}${id}${classes}`;
}


/**
 * Remove an element from DOM (https://stackoverflow.com/a/50475223)
 * Enables this usage: `document.getElementsByID('my_div').remove();`
 */
Element.prototype.remove = function() {
    this.parentElement.removeChild(this);
}


/**
 * Remove children from DOM (see above)
 */
NodeList.prototype.remove = HTMLCollection.prototype.remove = function() {
    for( var i = this.length - 1; i >= 0; i-- ) {
        if( this[i] && this[i].parentElement ) {
            this[i].parentElement.removeChild(this[i]);
        }
    }
}

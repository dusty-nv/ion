/**
 * Copies spacing and size styles from a source element to a destination wrapper,
 * and by default removes those settings from the source element and reverts them
 * to zero or undefined.  To preserve the original attributes of the source element,
 * set `retainSrc: true` in the options to avoid the reset and leave them unchanged.
 *
 * @param {HTMLElement} src - Source element to read styles from.
 * @param {HTMLElement} dst - Destination element to apply styles to.
 * @param {Object} [options={}]
 * @param {boolean} [options.float=true] - Copy float & clear from src to dst.
 * @param {boolean} [options.margin=true] - Copy margins from src to dst.
 * @param {boolean} [options.padding=true] - Copy padding from src to dst.
 * @param {boolean} [options.width=true] - Copy width from src to dst.
 * @param {boolean} [options.height=false] - Copy height from src to dst.
 * @param {boolean} [options.maxWidth=false] - Copy max-width from src to dst.
 * @param {boolean} [options.maxHeight=false] - Copy max-height from src to dst.
 * @param {boolean} [options.retainSrc=false] - Keep the original src settings.
 */
function wrapElementStyles(src, dst, options = {}) {
    const {
      float = true,
      margin = true,
      padding = true,
      width = true,
      height = false,
      maxWidth = false,
      maxHeight = false,
      retainSrc = false,
    } = options;

    console.debug(`Wrapping '${nodeToText(src)}' 🡪 '${nodeToText(dst)}' with options=${JSON.stringify(options)}`);

    const srcSnapshot = retainSrc ? snapshotInlineStyles(src, [
        "float", "clear", "margin", "padding",
        "width", "height", "maxWidth", "maxHeight",
        "display", "verticalAlign"]) : null;

    const cs = getComputedStyle(src);
    const ss = src.style;

    if( float ) {
      const srcFloat = (ss.float && ss.float != 'none') ? ss.float : 
                       (cs.float && cs.float != 'none') ? cs.float : null;
                       
      if( srcFloat ) 
        dst.style.float = srcFloat;

      dst.style.clear = ss.clear || cs.clear;
    }

    if( margin ) {
      if( ss.margin ) {
        dst.style.margin = ss.margin;
      } else {
        dst.style.marginTop = cs.marginTop;
        dst.style.marginRight = cs.marginRight;
        dst.style.marginBottom = cs.marginBottom;
        dst.style.marginLeft = cs.marginLeft;
      }
    }

    if( padding ) {
      if( ss.padding ) {
        dst.style.padding = ss.padding;
      } else {
        dst.style.paddingTop = cs.paddingTop;
        dst.style.paddingRight = cs.paddingRight;
        dst.style.paddingBottom = cs.paddingBottom;
        dst.style.paddingLeft = cs.paddingLeft;
      }
    }

    const widthAttr = src.getAttribute("width");
    const heightAttr = src.getAttribute("height");
    const inlineWidth = ss.width;
    const inlineHeight = ss.height;

    if( width ) {
      if( inlineWidth )
        dst.style.width = inlineWidth;
      else if( widthAttr )
        dst.style.width = widthAttr;
      else {
        dst.style.width = "auto";
        dst.style.maxWidth = "100%";
      }

      dst.style.display = "inline-block";
      dst.style.verticalAlign = "top";
    }

    if( height ) {
      if( inlineHeight )
        dst.style.height = inlineHeight;
      else if( heightAttr )
        dst.style.height = heightAttr;
    }

    if( maxWidth ) 
      dst.style.maxWidth = ss.maxWidth || cs.maxWidth;

    if( maxHeight ) 
      dst.style.maxHeight = ss.maxHeight || cs.maxHeight;

    if( retainSrc ) {
      restoreInlineStyles(src, srcSnapshot);
    }
    else {
      if( float ) src.style.float = 'none';
      if( margin ) src.style.margin = '0';
      if( padding ) src.style.padding = '0';

      if( width ) { 
        if( widthAttr ) src.setAttribute('width', '100%');
        else src.style.width = '100%';
      }

      if( width || height ) {
        if( heightAttr ) src.height = 'auto';
        else src.style.height = 'auto';
        src.style.display = 'block';
      }
    }
}

/**
 * Captures the current inline style values for a set of CSS properties.
 *
 * @param {HTMLElement} el
 * @param {string[]} props
 * @returns {Record<string, string>}
 */
function snapshotInlineStyles(el, props) {
    const out = {};
    for(const prop of props) out[prop] = el.style[prop];
    return out;
}

/**
 * Restores previously captured inline style values.
 *
 * @param {HTMLElement} el
 * @param {Record<string, string>} snapshot
 */
function restoreInlineStyles(el, snapshot) {
    for(const [prop, value] of Object.entries(snapshot)) {
      el.style[prop] = value;
    }
}

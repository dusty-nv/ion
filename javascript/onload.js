/**
 * Default page onload() event handler that automatically runs once
 * site HTML is parsed and DOM structure is populated by the browser.  
 * 
 * If code that runs here references external stylesheets, scripts, 
 * images, or other content that needs loaded, this event listener 
 * subscription should be changed from "DOMContentLoaded" to "load". 
 * 
 * @note Add any additional functions that should run upon page load  
 *       underneath the others here ⤵
 */
document.addEventListener("DOMContentLoaded", () =>  /* load */
{
    // install event handlers
    setupAdmonitions();
    setupScrollspy();
    setupGallery();

    // custom callbacks
    /* setupCustomPage(); */

    // log browser resolution for CSS debugging
    const vw = Math.max(document.documentElement.clientWidth || 0, window.innerWidth || 0);
    const vh = Math.max(document.documentElement.clientHeight || 0, window.innerHeight || 0);

    console.debug(`Client viewport:  ${vw}x${vh}px (dpr=${window.devicePixelRatio})`);
});

/**
 * Admonition expansion/collapse event handler for admonitions
 * with the .is-collapsible class applied (@see ion/admons.css)
 */
function setupAdmonitions() 
{
    document.addEventListener("click", (e) => {
      const title = e.target.closest(".admonition.is-collapsible .admonition-title");
    
      if( !title ) 
          return;

      title.parentElement.classList.toggle("collapsible-open");
      title.parentElement.classList.toggle("collapsible-closed");
    });
}

/**
 * Auto-expand/collapse the navtree TOC on user scrolling.
 * @note this requires Bootstrap for Scrollspy support.
 */
function setupScrollspy() 
{
    const content = document.querySelector("[data-bs-spy='scroll']");
    
    if( !content || !window.bootstrap ) 
        return;
    
    bootstrap.ScrollSpy.getOrCreateInstance(content);

    function openAncestors(el) {
      let node = el;
      while (node && node !== document) {
      const collapse = node.closest(".collapse");
      if (collapse) {
        const instance = bootstrap.Collapse.getOrCreateInstance(collapse, { toggle: false });
        instance.show();
      }
      node = collapse ? collapse.parentElement : null;
      }
    }

    content.addEventListener("activate.bs.scrollspy", () => {
      const active = document.querySelector(".doc-nav-link.active");
      if (active) openAncestors(active);
    });

}
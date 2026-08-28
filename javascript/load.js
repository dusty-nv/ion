/////////////////////////////////////////////////////////////////////
// Page onload() that runs once DOM content populated
/////////////////////////////////////////////////////////////////////

document.addEventListener("DOMContentLoaded", () => 
{
    // install event handlers
    setupAdmonitions();
    setupScrollspy();

    // log browser resolution for CSS debugging
    const vw = Math.max(document.documentElement.clientWidth || 0, window.innerWidth || 0);
    const vh = Math.max(document.documentElement.clientHeight || 0, window.innerHeight || 0);

    console.debug(`Client viewport:  ${vw}x${vh}px (dpr=${window.devicePixelRatio})`);
});


/*
 * Admonition expansion/collapse trigger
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

/* 
 * Auto-expand/collapse navtree toc on scroll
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
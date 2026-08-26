/////////////////////////////////////////////////////////////////////
// Collapsible region handlers
/////////////////////////////////////////////////////////////////////

// admonitions show/hide (installed on page load)
document.addEventListener("DOMContentLoaded", () => 
{
    document.addEventListener("click", (e) => {
      const title = e.target.closest(".admonition.is-collapsible .admonition-title");
      
      if( !title ) 
          return;

      title.parentElement.classList.toggle("collapsible-open");
      title.parentElement.classList.toggle("collapsible-closed");
    });

    // log browser resolution for CSS debugging
    const vw = Math.max(document.documentElement.clientWidth || 0, window.innerWidth || 0);
    const vh = Math.max(document.documentElement.clientHeight || 0, window.innerHeight || 0);

    console.debug(`Client viewport:  ${vw}x${vh}px (dpr=${window.devicePixelRatio})`);
});
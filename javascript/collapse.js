/////////////////////////////////////////////////////////////////////
// Collapsible region handlers
/////////////////////////////////////////////////////////////////////

// admonitions show/hide (installed on page load)
document.addEventListener("DOMContentLoaded", () => {
    document.addEventListener("click", (e) => {
      const title = e.target.closest(".admonition.is-collapsible .admonition-title");
      
      if( !title ) 
          return;

      title.parentElement.classList.toggle("collapsible-open");
      title.parentElement.classList.toggle("collapsible-closed");
    });
});
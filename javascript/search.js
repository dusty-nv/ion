/**
 * Search page upon submission of search form, redirecting to the nearest heading.
 * This function can either be called from the `onsubmit` inline event handler of
 * the <form> in HTML like below, or you can register it on page load via listener:
 *   
 *   <form id="searchForm" onsubmit="searchPage(event)">
 * 
 * Or via event listener: 
 * 
 *   document.getElementById("searchForm").addEventListener("submit", searchPage);
 * 
 * This function does not rely on any specific name, class, or ID being assigned
 * to the form or inputs - just that the form have an <input> of type="search"
 */
function searchPage(event) 
{
    event.preventDefault();

    const form = event.target;
    const input = form.querySelector('input[type="search"]');

    if( !input ) {
      console.warn('searchPage() could not find element with <input type="search"> in the form');
      return;
    }

    const query = input.value.trim().toLowerCase();

    if( !query )
      return;

    console.log(`Searching page for query:  "${query}"`);

    // traverse the page content & redirect to first result
    const root = document.querySelector('main') || document.body;
    const walker = document.createTreeWalker(root, NodeFilter.SHOW_TEXT);

    let node = null, found = false;

    while((node = walker.nextNode())) {
      if( node.nodeValue.toLowerCase().includes(query) ) {
        const el = node.parentElement;
        el.scrollIntoView({ behavior: "smooth", block: "center" });
        el.style.background = "rgba(255,150,50,100%)"; // "rgb(var(--bs-warning-rgb))"
        console.log(`Found search query "${query}" in element ${nodeToText(node)} with parent [${nodeToText(node.parentElement)}]`);
        found = true;
        setTimeout(() => (el.style.background = ""), 1500);
        break;
      }
    }

    if( !found )
      showAlert(`No search matches for "${query}" found.`, 'warning', 2500);
}

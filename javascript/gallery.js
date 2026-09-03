/**
 * Initializes zoom and hover behavior for gallery media elements.
 *
 * Scans the page for gallery images/videos, applies any required wrappers or
 * classes, and wires up the interactions used for cropping, hover zoom, and
 * responsive layout handling.
 *
 * Intended to be called once after the gallery markup is rendered.
 */
function setupGallery() 
{
    const galleryEl = document.getElementById('imgGalleryModal');
    const galleryImg = document.getElementById('imgGallerySrc');

    document.addEventListener('click', (e) => {
      const img = e.target.closest('img.zoomable, img.gallery');

      if (!img) 
          return;

      galleryImg.src = img.src;
      galleryImg.title = img.title;

      bootstrap.Modal.getOrCreateInstance(galleryEl, {
        backdrop: true,
        keyboard: true
      }).show();
    });

    galleryEl.addEventListener('click', (e) => {
      if (e.target !== galleryImg) {
        bootstrap.Modal.getInstance(galleryEl)?.hide();
      }
    });

    galleryImg.addEventListener('click', (e) => {
      e.stopPropagation();
    });

    galleryEl.addEventListener('hidden.bs.modal', () => {
      galleryImg.src = '';
      galleryImg.title = '';
    });

    document.querySelectorAll(
      '.image-grid img, .image-grid video, img.zoomable, video.zoomable'
    ).forEach(wrapGalleryElement);
}


/**
 * Wrap an image or video element that has been enabled with expanded
 * gallery view inside a parent .zoom-crop span that provides in-place
 * cropping & clipping for containing layout transforms that alter the 
 * element's position and/or size (like magnification or x/y offsets)
 */
function wrapGalleryElement(el) 
{
    if( el.parentElement?.classList.contains('zoom-crop') ) 
        return;

    const wrap = document.createElement('span');
    wrap.className = 'zoom-crop';

    wrapElementStyles(el, wrap);

    //el.style.maxWidth = '100%';
    //el.style.height = 'auto';
    //el.style.display = 'block';
    //el.classList.add('zoomed');
    
    el.parentNode.insertBefore(wrap, el);

    wrap.appendChild(el);
}

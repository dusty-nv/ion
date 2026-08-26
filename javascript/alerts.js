/**
 * Shows a page-wide Bootstrap toast message, or falls back to alert() if no toast exists.
 * See here for info on toast alerts: https://getbootstrap.com/docs/5.3/components/toasts/
 * 
 * @param {string} message - The text to display in the toast.
 * @param {string} level - Bootstrap text-bg level to apply.
 *                         (e.g. 'success', 'warning', 'danger', 'info')
 * @param {number|null} timeout - Optional auto-dismiss timeout in ms.
 *    If omitted or null, the toast stays open until dismissed by the user.
 */
function showAlert(message, level = 'warning', timeout = null) {
    console.log(`${level.toUpperCase()}:  ${message}`);
    const toastEl = document.querySelector('.toast');

    if (!toastEl) {
      alert(message);
      return;
    }

    const body = toastEl.querySelector('.toast-body');
    if (body) body.textContent = message;

    const levels = ['primary', 'secondary', 'success', 'danger', 'warning', 'info', 'light', 'dark'];
    toastEl.classList.remove(...levels.map(l => `text-bg-${l}`));
    toastEl.classList.add(`text-bg-${level}`);

    const toast = bootstrap.Toast.getOrCreateInstance(toastEl, {
      autohide: timeout != null,
      delay: timeout ?? 5000
    });

    toast.show();
  }


  function searchAlert(message) {
    const toastBody = document.querySelector('#searchToast .toast-body');
    if (toastBody) toastBody.textContent = message;

    const toastEl = document.getElementById('searchToast');
    if (toastEl && window.bootstrap) {
      bootstrap.Toast.getOrCreateInstance(toastEl).show();
    } else {
      alert(message);
    }
}

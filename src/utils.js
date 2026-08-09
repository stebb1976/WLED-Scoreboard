// JavaScript for Water Polo Scoreboard Utilities Functions

function formatTime(seconds) {
  const minutes = Math.floor(seconds / 60);
  const remainingSeconds = seconds % 60;
  return String(minutes).padStart(2, '0') + ":" + String(remainingSeconds).padStart(2, '0');
}

function isNumber(str) {
    return !isNaN(str) && str.trim() !== ""; // Ensure it's not empty or whitespace
}

// Show a message on the page (and in the console) so failures are not silent
function showError(message) {
  console.error(message);
  let banner = document.getElementById('errorBanner');
  if (!banner) {
    banner = document.createElement('div');
    banner.id = 'errorBanner';
    banner.style.cssText = 'position: fixed; top: 0; left: 0; right: 0; z-index: 1000; padding: 8px; ' +
      'background-color: #c9535a; color: #ffffff; font-size: 16px; text-align: center;';
    document.body.appendChild(banner);
  }
  banner.textContent = message;
  clearTimeout(showError.hideTimer);
  showError.hideTimer = setTimeout(() => { banner.remove(); }, 8000);
}

// Send a command to the controller. Rejects (after showing the error) when the
// request cannot be made or the controller rejects it, so callers can undo any
// state they optimistically updated.
function sendCommand(path) {
  return fetch(path)
    .then((response) => {
      if (!response.ok) {
        return response.text().then((body) => {
          const detail = body ? ': ' + body.trim() : '';
          throw new Error(response.status + ' ' + response.statusText + detail);
        });
      }
      return response;
    })
    .catch((error) => {
      showError('Command ' + path + ' failed - ' + error.message);
      throw error;
    });
}

// Look up an element, reporting instead of failing silently when it is missing
function getElement(id) {
  const element = document.getElementById(id);
  if (!element) showError("Page element '" + id + "' is missing");
  return element;
}

function bindEvent(id, eventName, handler) {
  const element = getElement(id);
  if (element) element.addEventListener(eventName, handler);
}

// Bind a control that only exists on some pages
function bindOptionalEvent(id, eventName, handler) {
  const element = document.getElementById(id);
  if (element) element.addEventListener(eventName, handler);
  else console.info("Optional element '" + id + "' is not on this page");
}

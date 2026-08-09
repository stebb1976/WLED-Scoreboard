// JavaScript for Water Polo Scoreboard Home Page

let displayOn = INITIAL_DISPLAY_ON_STATE; // Set the initial display state

function toggleDisplayOn() {
  displayOn = !displayOn;
  setDisplayOnButtonState();
  sendCommand('/toggleDisplayOn').catch(() => {
    //The controller did not accept the command, so show the state it is still in
    displayOn = !displayOn;
    setDisplayOnButtonState();
  });
}

function setDisplayOnButtonState() {
  const btnLEDToggle = getElement('btnLEDToggle');
  if (!btnLEDToggle) return;
  if (displayOn) {
    btnLEDToggle.style.backgroundColor = '#63de3e';
    btnLEDToggle.textContent = 'Display On';
  } else {
    btnLEDToggle.style.backgroundColor = '#c9535a';
    btnLEDToggle.textContent = 'Display Off';
  }
}

document.addEventListener("DOMContentLoaded", () => {
    bindEvent('btnLEDToggle', 'click', toggleDisplayOn);
});
